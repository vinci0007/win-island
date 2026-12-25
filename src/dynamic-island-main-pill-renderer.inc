// Member methods of Renderer: each configured column has one independent format/cache.
IDWriteTextFormat* ConfiguredColumnFormat(const Settings& settings,size_t index) {
    index=std::min(index,kMaxMainPillColumns-1);
    const auto& style=settings.mainPillUnifiedStyle?settings.mainPillUnifiedTextStyle:settings.mainPillColumns[index].style;
    const auto family=style.fontFamily.empty()?(settings.fontFamily.empty()?std::wstring(L"Segoe UI"):settings.fontFamily):style.fontFamily;
    const int points=ClampInt(style.fontSizePt,6,32);
    if(configuredColumnFormats_[index]&&configuredColumnFamilies_[index]==family&&configuredColumnPoints_[index]==points)
        return configuredColumnFormats_[index].Get();
    configuredColumnFormats_[index].Reset();configuredColumnFamilies_[index]=family;configuredColumnPoints_[index]=points;
    for(auto& cache:configuredWidthCache_)cache.valid=false;
    dwriteFactory_->CreateTextFormat(family.c_str(),nullptr,DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,points*96.0f/72.0f,L"",&configuredColumnFormats_[index]);
    auto* format=configuredColumnFormats_[index].Get();
    if(format){format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);}
    return format?format:idleTextFormat_.Get();
}
float ConfiguredTextWidth(const std::wstring& text,IDWriteTextFormat* format,size_t column) {
    if(text.empty())return 0.0f;
    const std::wstring key=WidestDigitForm(text);
    const size_t slot=column*8+std::hash<std::wstring>{}(key)%8;
    return MeasureTextWidthCached(key,format,configuredWidthCache_[slot]);
}
void ConfigureMainPillMetrics(const SharedState& state,const Settings& settings,IdleStripMetrics& metrics,double now) {
    metrics.columns.clear();SYSTEMTIME today{};GetLocalTime(&today);
    const auto traffic=CollapsedTraffic(state.traffic);
    for(int i=0;i<ClampInt(settings.mainPillColumnCount,1,8);++i) {
        PillConfiguredColumnMetrics column;column.index=i;
        auto* format=ConfiguredColumnFormat(settings,i);
        const auto& style=settings.mainPillUnifiedStyle?settings.mainPillUnifiedTextStyle:settings.mainPillColumns[i].style;
        column.rowHeight=PillRowHeight(format);column.gap=ClampInt(style.lineSpacingPx,0,32);
        for(const auto& content:PillTokens(settings.mainPillColumns[i].contents)) {
            if(column.blocks.size()>=6)break;
            PillBlockMetrics block;
            if(content==L"holiday")block.rows=HolidayCountdownRows(settings,PillDayNumber(today));
            else if(content==L"time")block.rows=MainPillConfiguredTimeRows(settings,today);
            else if(content==L"weather"&&settings.mainPillShowWeather&&settings.weather) {
                block.kind=PillBlockKind::Weather;wchar_t text[48]{};
                if(state.weather.hasData&&now-state.weather.lastUpdated<3600)swprintf_s(text,L"%.0f°",state.weather.temperature);
                else wcscpy_s(text,ARRAYSIZE(text),L"--°");
                block.rows={text,L" "};block.width=std::max(column.rowHeight,ConfiguredTextWidth(text,format,i));
                if(settings.airQualityInPill){const auto aqi=AqiViewFor(state.airQuality,state.weather,settings.airQualityScale);
                    if(aqi.valid)block.rows.push_back(L"AQI "+std::to_wstring(aqi.value));}
            } else if(content==L"hardware"&&settings.hardwareMonitorInPill) {
                block.kind=PillBlockKind::Hardware;
                if(settings.mainPillHardwareCpu)block.cells[0]=L"CPU "+std::to_wstring(state.system.cpuPercent)+L"%";
                if(settings.mainPillHardwareGpu)block.cells[1]=state.system.gpuPercent>=0?L"GPU "+std::to_wstring(state.system.gpuPercent)+L"%":L"GPU --";
                if(settings.mainPillHardwareRam)block.cells[2]=L"RAM "+std::to_wstring(state.system.memoryPercent)+L"%";
                if(settings.mainPillHardwareDisk)block.cells[3]=L"SYS "+std::to_wstring(100-state.system.diskFreePercent)+L"%";
                const bool top=!block.cells[0].empty()||!block.cells[1].empty(),bottom=!block.cells[2].empty()||!block.cells[3].empty();
                if(!top&&bottom){block.cells[0]=block.cells[2];block.cells[1]=block.cells[3];block.cells[2].clear();block.cells[3].clear();}
                if(top||bottom)block.rows.push_back(L" ");if(top&&bottom)block.rows.push_back(L" ");
                block.firstColumn=std::max(ConfiguredTextWidth(block.cells[0],format,i),ConfiguredTextWidth(block.cells[2],format,i));
                block.secondColumn=std::max(ConfiguredTextWidth(block.cells[1],format,i),ConfiguredTextWidth(block.cells[3],format,i));
                block.width=block.firstColumn+block.secondColumn+(block.firstColumn&&block.secondColumn?10.0f:0.0f);
                if(settings.mainPillHardwareActiveDisk) {
                    std::wstring disk=state.system.activeDiskAvailable?L"IO "+state.system.activeDisk:state.system.activeDiskSupported?L"IO idle":L"IO --";
                    if(state.system.activeDiskAvailable)disk+=L" R "+FormatNetworkRate(state.system.activeDiskReadBytes)+L" W "+FormatNetworkRate(state.system.activeDiskWriteBytes);
                    block.rows.push_back(disk);
                }
            } else if(content==L"network") {
                block.kind=PillBlockKind::Network;
                if(settings.mainPillHardwareUpload){block.rows.push_back(FormatNetworkRate(state.system.netUpBytesPerSec));block.icons.push_back(1);}
                if(settings.mainPillHardwareDownload){block.rows.push_back(FormatNetworkRate(state.system.netDownBytesPerSec));block.icons.push_back(2);}
            } else if(content==L"transfer"&&settings.transfers&&settings.transfersInPill&&!traffic.items.empty()) {
                metrics.transfer = true; // opt-in block, never an automatic badge
                block.rows.push_back(L"任务 · "+(traffic.items.front().source.empty()?std::wstring(L"传输"):traffic.items.front().source));
                block.rows.push_back(FormatNetworkRate(std::max(traffic.up,traffic.down)));
            }
            if(block.rows.empty())continue;
            for(const auto& row:block.rows)block.width=std::max(block.width,ConfiguredTextWidth(row,format,i));
            if(block.kind==PillBlockKind::Network)block.width+=column.rowHeight+5.0f;
            column.width=std::max(column.width,block.width);column.blocks.push_back(std::move(block));
        }
        if(column.blocks.empty())continue;
        size_t rows=0;for(const auto& block:column.blocks)rows+=block.rows.size();
        column.height=14.0f+rows*column.rowHeight+(rows?rows-1:0)*column.gap;
        metrics.columns.push_back(std::move(column));
    }
    float height=metrics.columns.empty()?0.0f:36.0f,width=IdleStripLayout::kPadX*2;
    for(const auto& column:metrics.columns){height=std::max(height,column.height);width+=column.width;}
    if(metrics.columns.size()>1)width+=(metrics.columns.size()-1)*(IdleStripLayout::kSlotGap*2+IdleStripLayout::kDividerWidth);
    if(metrics.hasPrivacy)width+=IdleStripLayout::kPrivacyReserve;
    if(metrics.mediaSourceRows)width=std::max(width,metrics.mediaSourceWidth+IdleStripLayout::kPadX*2);
    MONITORINFO info{sizeof(info)};GetMonitorInfoW(GetAnchorMonitorFor(settings.targetMonitor),&info);
    const float screenWidth=info.rcMonitor.right>info.rcMonitor.left?(info.rcMonitor.right-info.rcMonitor.left)/std::max(0.1f,settings.sizeScale):1100.0f;
    metrics.baseHeight=height;metrics.totalHeight=height+metrics.mediaSourceRows*40.0f+(metrics.mediaSources.size()>6&&metrics.mediaSourceRows?16.0f:0.0f);
    metrics.totalWidth=Clamp(std::ceil(width/2.0f)*2.0f,72.0f,std::max(72.0f,std::min(1100.0f,screenWidth-48.0f)));
}
void DrawNetworkCloudIcon(bool upload,D2D1_RECT_F rect) {
    const size_t index=upload?0:1;
    if(!networkCloudIcons_[index]) {
        ComPtr<ID2D1GeometrySink> sink;d2dFactory_->CreatePathGeometry(&networkCloudIcons_[index]);
        if(!networkCloudIcons_[index]||FAILED(networkCloudIcons_[index]->Open(&sink)))return;
        // Lucide cloud-upload/cloud-download (ISC), retrieved from Iconify.
        // Exact cloud arcs from the 24x24 SVG; no font-dependent arrow glyph.
        sink->BeginFigure(D2D1::Point2F(5,16.75f),D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(15.71f,9),D2D1::SizeF(7,7),0,D2D1_SWEEP_DIRECTION_CLOCKWISE,D2D1_ARC_SIZE_LARGE));
        sink->AddLine(D2D1::Point2F(17.5f,9));
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(19,17.742f),D2D1::SizeF(4.5f,4.5f),0,D2D1_SWEEP_DIRECTION_CLOCKWISE,D2D1_ARC_SIZE_SMALL));
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
        sink->BeginFigure(D2D1::Point2F(12,13),D2D1_FIGURE_BEGIN_HOLLOW);sink->AddLine(D2D1::Point2F(12,21));sink->EndFigure(D2D1_FIGURE_END_OPEN);
        sink->BeginFigure(D2D1::Point2F(9,upload?16.0f:18.0f),D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddLine(D2D1::Point2F(12,upload?13.0f:21.0f));sink->AddLine(D2D1::Point2F(15,upload?16.0f:18.0f));sink->EndFigure(D2D1_FIGURE_END_OPEN);
        if(FAILED(sink->Close())){networkCloudIcons_[index].Reset();return;}
    }
    const float size=std::min(rect.right-rect.left,rect.bottom-rect.top);D2D1_MATRIX_3X2_F old;target_->GetTransform(&old);
    target_->SetTransform(D2D1::Matrix3x2F::Scale(size/24,size/24)*D2D1::Matrix3x2F::Translation(
        rect.left+(rect.right-rect.left-size)*0.5f,rect.top+(rect.bottom-rect.top-size)*0.5f)*old);
    EnsureRoundJoinStyle();target_->DrawGeometry(networkCloudIcons_[index].Get(),textBrush_.Get(),1.8f,roundJoinStyle_.Get());
    target_->SetTransform(old);
}
void DrawConfiguredMainPill(const SharedState& state,const Settings& settings,const IdleStripMetrics& metrics,D2D1_RECT_F rect,double now) {
    if(metrics.columns.empty())return;
    float total=0;for(const auto& column:metrics.columns)total+=column.width;
    const float separator=IdleStripLayout::kSlotGap*2+IdleStripLayout::kDividerWidth;
    total+=(metrics.columns.size()-1)*separator;
    const float left=rect.left+IdleStripLayout::kPadX,right=rect.right-IdleStripLayout::kPadX-(metrics.hasPrivacy?IdleStripLayout::kPrivacyReserve:0);
    const float fit=std::min(1.0f,std::max(1.0f,right-left)/std::max(1.0f,total));
    D2D1_MATRIX_3X2_F old;target_->GetTransform(&old);if(fit<1)target_->SetTransform(D2D1::Matrix3x2F::Scale(fit,1,D2D1::Point2F(left,rect.top))*old);
    float x=left+std::max(0.0f,right-left-total)*0.5f;textBrush_->SetOpacity(0.96f);
    for(size_t n=0;n<metrics.columns.size();++n) {
        const auto& column=metrics.columns[n];auto* format=ConfiguredColumnFormat(settings,column.index);if(!format)continue;
        const auto alignment=format->GetTextAlignment();format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        const float contentHeight=column.height-14.0f;float y=rect.top+(metrics.baseHeight-contentHeight)*0.5f;
        for(const auto& block:column.blocks) {
            for(size_t row=0;row<block.rows.size();++row) {
                D2D1_RECT_F r=D2D1::RectF(x,y,x+column.width,y+column.rowHeight);
                if(block.kind==PillBlockKind::Weather&&row==1) {
                    const float size=column.rowHeight;const float cx=x+column.width*0.5f;
                    if(state.weather.hasData&&now-state.weather.lastUpdated<3600)
                        DrawSkyScene(D2D1::RectF(cx-size*0.5f,y,cx+size*0.5f,y+size),SkyInputFor(state.weather,state.airQuality),now,SkyArt::Detail::Mini,settings);
                    else {target_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx,y+size*0.6f),2,3),textBrush_.Get(),1);}
                } else if(block.kind==PillBlockKind::Hardware&&row<2&&block.rows[row]==L" ") {
                    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                    for(size_t cell=0;cell<2;++cell) {
                        const auto& text=block.cells[row*2+cell];if(text.empty())continue;
                        const float dx=cell?block.firstColumn+(block.firstColumn&&block.secondColumn?10.0f:0.0f):0;
                        const float width=cell?block.secondColumn:block.firstColumn;
                        target_->DrawTextW(text.c_str(),static_cast<UINT32>(text.size()),format,D2D1::RectF(x+dx,y,x+dx+width,y+column.rowHeight),textBrush_.Get());
                    }
                    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                } else {
                    if(block.kind==PillBlockKind::Network) {
                        DrawNetworkCloudIcon(block.icons[row]==1,D2D1::RectF(x,y,x+column.rowHeight,y+column.rowHeight));
                        r.left+=column.rowHeight+5;format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                    }
                    const auto& text=block.rows[row];target_->DrawTextW(text.c_str(),static_cast<UINT32>(text.size()),format,r,textBrush_.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
                    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                }
                y+=column.rowHeight+column.gap;
            }
        }
        format->SetTextAlignment(alignment);x+=column.width;
        if(n+1<metrics.columns.size()) {
            x+=IdleStripLayout::kSlotGap;
            if(auto* brush=AcquireBrush(WithAlpha(material_.hairline,settingsOpacity_*material_.hairline.a)))
                target_->FillRectangle(D2D1::RectF(x,rect.top+9,x+1,rect.top+metrics.baseHeight-9),brush);
            x+=IdleStripLayout::kSlotGap+1;
        }
    }
    textBrush_->SetOpacity(1);target_->SetTransform(old);
}
