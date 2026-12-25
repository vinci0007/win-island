// Renderer members. Cache only this page's shaped lines; no event pointers survive
// a frame or a settings reload. The same layout works in the idle and media decks.
struct HolidayLine {
    std::wstring text;
    ComPtr<IDWriteTextFormat> format;
    ComPtr<IDWriteTextLayout> layout;
    float width = 0, height = 0, cap = 0;
};
std::array<HolidayLine, 18> holidayLines_{};

void DrawHolidayDashboard(D2D1_RECT_F rect, const Settings& settings, const SYSTEMTIME& local) {
    const bool zh = g_uiLanguage.load(std::memory_order_relaxed) == static_cast<int>(UiLanguage::ChineseSimplified);
    const int today = PillDayNumber(local);
    const auto selection = SelectHolidays(settings, today);
    const auto* focus = selection.focus();
    const float width = std::max(MediaLayout::kExpandedWidth, rect.right - rect.left);
    const float left = (rect.left + rect.right - width) * 0.5f + 21, right = left + width - 43;
    const float top = rect.top + std::max(0.0f, rect.bottom - rect.top - MediaLayout::kExpandedHeight) * 0.5f;
    auto* ink = textBrush_.Get();
    auto* muted = AcquireBrush(WithAlpha(material_.textPrimary, 0.72f * settingsOpacity_));
    auto* accent = accentBrush_.Get();
    size_t slot = 0;
    auto line = [&](const std::wstring& text, IDWriteTextFormat* font, ID2D1SolidColorBrush* brush,
                    float x, float end, float y, float cap, bool alignRight = false) {
        if (!font || !brush || text.empty() || slot >= holidayLines_.size() || end <= x) return;
        auto& c = holidayLines_[slot++];
        const float w = end - x;
        if (!c.layout || c.text != text || c.format.Get() != font || std::abs(w - c.width) > 0.1f || c.cap != cap) {
            c.text = text; c.format = font; c.width = w; c.cap = cap;
            c.layout = MakeLineLayout(text, font, w, nullptr, true);
            if (!c.layout) return;
            if (font->GetFontSize() > cap) c.layout->SetFontSize(cap, {0, static_cast<UINT32>(text.size())});
            DWRITE_TEXT_METRICS tm{}; c.layout->GetMetrics(&tm); c.height = tm.height;
        }
        c.layout->SetTextAlignment(alignRight ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
        target_->DrawTextLayout(D2D1::Point2F(x, top + y - c.height * 0.5f), c.layout.Get(), brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    };
    const auto lunar = ChineseLunarFor(local);
    auto date = HolidayDate(today, true);
    if (lunar.valid) {
        date += L"   ·   ";
        if (zh) date += ChineseLunarDateText(lunar);
        else date += std::wstring(lunar.leapMonth ? L"Lunar leap " : L"Lunar ") + std::to_wstring(lunar.month) + L"/" + std::to_wstring(lunar.day);
    }
    line(zh ? L"节日与重要日期" : L"Holidays", textFormat_.Get(), ink, left+6, left+132, 22, 15);
    line(date, smallTextFormat_.Get(), muted, left+134, right-3, 22, 12, true);
    if (!focus) {
        line(zh ? L"暂无可用的节日日期" : L"No upcoming dates", textFormat_.Get(), muted, left+6, right, 92, 15);
        return;
    }

    struct Row { const HolidayEvent* event; PCWSTR label; };
    std::array<Row, 3> rows{};
    int n = 0;
    auto add = [&](const HolidayEvent* event, PCWSTR label) {
        if (!event || event == focus || n == 3) return;
        for (int i = 0; i < n; ++i) if (rows[i].event == event) return;
        rows[n++] = {event, label};
    };
    if (settings.holidayShowPrevious) add(selection.previous, zh ? L"上一节日" : L"Previous");
    // A birthday during a break gets its own row, not the next festival's slot.
    const HolidayEvent *personal = nullptr, *festival = nullptr;
    for (const auto& event : settings.holidayEvents) {
        if (event.lastDay < today || &event == focus) continue;
        if (event.custom() && !personal) personal = &event;
        if (!event.custom() && !festival && (settings.holidayShowNext || event.firstDay <= today)) festival = &event;
        if (personal && festival) break;
    }
    if (festival) add(festival, festival->firstDay <= today ? HolidayCategory(*festival, zh) : (zh ? L"下一节日" : L"Next"));
    if (personal) add(personal, HolidayCategory(*personal, zh));
    const float bottom = 155.0f - n * 20.0f;
    const float mid = (36.0f + bottom) * 0.5f;
    DrawCard(D2D1::RectF(left, top+36, right, top+bottom), 12);
    const float split = right - 112;
    line(HolidayName(*focus, zh), clockFormat_.Get(), ink, left+13, split, mid-10, 19);
    line(HolidayDistance(*focus, today, zh), dateDashboardFormat_.Get(), accent, split+2, right-12, mid-10, zh ? 17 : 14, true);
    line(HolidayRange(*focus), smallTextFormat_.Get(), muted, left+13, split, mid+12, 12);
    line(HolidayCategory(*focus, zh), smallTextFormat_.Get(), muted, split, right-12, mid+12, 12, true);
    for (int i = 0; i < n; ++i) {
        const auto& e = *rows[i].event;
        const float y = bottom + (169 - bottom) * (i + 0.5f) / n + 2;
        const auto label = e.kind == HolidayKind::Regional ? HolidayCategory(e, zh) :
                           e.kind == HolidayKind::CustomLunar && !zh ? L"Lunar date" : rows[i].label;
        line(label, smallTextFormat_.Get(), muted, left+5, left+76, y, 11);
        line(HolidayName(e, zh), boldTextFormat_.Get(), ink, left+78, right-141, y, 13);
        line(HolidayDate(e.lastDay < today ? e.lastDay : e.firstDay, false), smallTextFormat_.Get(), muted, right-138, right-89, y, 12, true);
        line(HolidayDistance(e, today, zh), smallTextFormat_.Get(), ink, right-87, right-5, y, 12, true);
    }
}
