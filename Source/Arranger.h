// Arranger buttons: SHIFT (write), START / STOP, intro, variations, fills, ending
struct Arranger : Component, Timer
{
    Arp& a;
    TextButton shift { "SHIFT" }, start { "START" }, stop { "STOP" }, map { "MAP" }, sc[Arp::SCENES];
    bool mapping = false;
    std::function<void()> onChange;
    int shown = -1, ticks = 0;
    Arranger(Arp& p) : a(p)
    {
        const char* n[] = { "INTRO", "VAR 1", "VAR 2", "VAR 3", "VAR 4", "FILL 1", "FILL 2", "FILL 3", "FILL 4", "ENDING" };
        for (auto* b : { &shift, &start, &stop, &map }) addAndMakeVisible(b);
        for (int i = 0; i < Arp::SCENES; ++i)
        {
            sc[i].setButtonText(n[i]); addAndMakeVisible(sc[i]);
            sc[i].onClick = [this, i] { click(i); };
        }
        shift.onClick = [this] { click(Arp::T_SHIFT); };
        start.onClick = [this] { click(Arp::T_START); };
        stop.onClick = [this] { click(Arp::T_STOP); };
        map.onClick = [this] { mapping = !mapping; a.learn = -1; timerCallback(); };
        startTimerHz(15);
    }
    void click(int target)
    {
        if (!mapping) a.perform(target);
        else if (a.learn.load() == target)   // second click: remove the mapping
        { a.midiMap[target] = -1; a.keyMap[target] = 0; a.learn = -1; a.mapDirty = true; }
        else
        {
            a.learn = target;
            if (auto* editor = getParentComponent()) editor->grabKeyboardFocus();
        }
        timerCallback();
    }
    Button& button(int target)
    { return target < Arp::SCENES ? sc[target] : target == Arp::T_SHIFT ? shift : target == Arp::T_START ? start : stop; }
    String mapped(int target) const
    {
        String text;
        const int m = a.midiMap[target].load(), k = a.keyMap[target].load();
        if (m >= 128) text = "CC" + String(m - 128);
        else if (m >= 0) text = MidiMessage::getMidiNoteName(m, true, true, 3);
        if (k != 0) text << (text.isEmpty() ? "" : " / ") << KeyPress(k).getTextDescription().toUpperCase();
        return text.isEmpty() ? String("-") : text;
    }
    void timerCallback() override
    {
        map.setToggleState(mapping, dontSendNotification);
        const char* names[] = { "INTRO", "VAR 1", "VAR 2", "VAR 3", "VAR 4", "FILL 1", "FILL 2", "FILL 3", "FILL 4", "ENDING", "SHIFT", "START", "STOP" };
        for (int i = 0; i < Arp::TARGETS; ++i)
            button(i).setButtonText(!mapping ? String(names[i]) : String(names[i]) + (a.learn.load() == i ? String(" ...") : mapped(i) == "-" ? String() : "=" + mapped(i)));
        if (++ticks % 8 == 0) a.refreshUsed();
        shift.setToggleState(a.shift.load(), dontSendNotification);
        start.setToggleState(a.run.load(), dontSendNotification);
        const int now = a.scene.load(), next = a.queued.load();
        for (int i = 0; i < Arp::SCENES; ++i)   // lit = current, blinking = waiting for the bar line
            sc[i].setToggleState(i == now || (i == next && ticks % 4 < 2), dontSendNotification);
        if (now != shown) { shown = now; if (onChange) onChange(); }
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(r.getHeight() / 2).reduced(0, 1), bottom = r.reduced(0, 1);
        const int w = getWidth() / 7;
        auto place = [w](Rectangle<int>& row, Component& c) { c.setBounds(row.removeFromLeft(w).reduced(2, 0)); };
        place(top, shift); place(top, sc[Arp::S_INTRO]);
        for (int i = 0; i < 4; ++i) place(top, sc[Arp::S_VAR1 + i]);
        place(top, sc[Arp::S_END]);
        place(bottom, start); place(bottom, stop);
        for (int i = 0; i < 4; ++i) place(bottom, sc[Arp::S_FILL1 + i]);
        place(bottom, map);
    }
    void paintOverChildren(Graphics& g) override   // dot = this scene has notes
    {
        g.setColour(noteCol);
        for (int i = 0; i < Arp::SCENES && !mapping; ++i)
            if (a.sceneUsed[i].load()) g.fillEllipse((float) sc[i].getX() + 6, (float) sc[i].getBounds().getCentreY() - 2.5f, 5.0f, 5.0f);
        if (a.shift.load()) g.drawRoundedRectangle(shift.getBounds().toFloat(), 5.0f, 1.5f);
    }
};
