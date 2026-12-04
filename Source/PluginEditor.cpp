#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

namespace {
using Rect = juce::Rectangle<float>;
using Color = juce::Colour;
const Color bg { 0xff111315 };
const Color ivory { 0xffe0dfd8 };
const Color muted { 0xffa4aba9 };
const Color green { 0xff8fd657 };
const Color turquoise { 0xff66d3a6 };
const Color amber { 0xffffc447 };
const Color hot { 0xffef5246 };
const Color bezelDark { 0xff090b0b };

void drawLabel(juce::Graphics& g, juce::String t, float x, float y, float w, float h,
          float pts, Color c, bool bold = false,
          juce::Justification just = juce::Justification::centredLeft) {
    auto font = juce::Font { juce::FontOptions(pts) };
    font.setBold(bold);
    g.setFont(font);
    g.setColour(c);
    g.drawFittedText(t, { juce::roundToInt(x), juce::roundToInt(y),
                          juce::roundToInt(w), juce::roundToInt(h) }, just, 1);
}

void bevel(juce::Graphics& g, Rect r, float corner, Color upper, Color lower, bool sunken = false) {
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillRoundedRectangle(r.translated(1.5f, 3.0f), corner);
    juce::ColourGradient gradient(upper, r.getX(), r.getY(), lower, r.getX(), r.getBottom(), false);
    g.setGradientFill(gradient);
    g.fillRoundedRectangle(r, corner);
    g.setColour((sunken ? juce::Colours::black : juce::Colours::white).withAlpha(0.33f));
    g.drawLine(r.getX() + corner, r.getY() + 0.6f, r.getRight() - corner, r.getY() + 0.6f, 1.25f);
    g.setColour((sunken ? juce::Colours::white : juce::Colours::black).withAlpha(0.48f));
    g.drawLine(r.getX() + corner, r.getBottom() - 1.1f, r.getRight() - corner, r.getBottom() - 1.1f, 1.1f);
    g.setColour(juce::Colour(0xff0a0d0e).withAlpha(0.72f));
    g.drawRoundedRectangle(r.reduced(0.7f), corner, 1.2f);
}

void inset(juce::Graphics& g, Rect r, float radius = 6.0f) {
    g.setColour(juce::Colour(0xff070909));
    g.fillRoundedRectangle(r, radius);
    g.setColour(juce::Colours::black);
    g.drawRoundedRectangle(r, radius, 2.7f);
    g.setColour(juce::Colour(0xff8f979d).withAlpha(0.55f));
    g.drawLine(r.getX() + radius, r.getBottom() - 2.2f,
               r.getRight() - radius, r.getBottom() - 2.2f, 1.2f);
    auto inner = r.reduced(3.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff090e0d), inner.getX(), inner.getY(),
                                           juce::Colour(0xff1b211e), inner.getX(), inner.getBottom(), false));
    g.fillRoundedRectangle(inner, juce::jmax(1.0f, radius - 2.0f));
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    g.fillRect(inner.getX() + 1.0f, inner.getY() + 4.0f, 1.0f, inner.getHeight() - 8.0f);
}

void screw(juce::Graphics& g, float x, float y, float r = 10.0f) {
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.fillEllipse(x - r - 2, y - r - 2, 2 * r + 4, 2 * r + 4);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9fa5a8), x - r, y - r,
                                           juce::Colour(0xff292e33), x + r, y + r, false));
    g.fillEllipse(x - r, y - r, 2 * r, 2 * r);
    g.setColour(juce::Colour(0xffcfd2d1).withAlpha(0.68f));
    g.drawEllipse(x - r + 2.0f, y - r + 2.0f, 2 * r - 4, 2 * r - 4, 0.85f);
    g.setColour(juce::Colour(0xff0e1012));
    g.drawLine(x - r * 0.55f, y - r * 0.31f, x + r * 0.55f, y + r * 0.31f, 3.0f);
    g.setColour(juce::Colour(0xffd9dcda).withAlpha(0.5f));
    g.drawLine(x - r * 0.5f, y - r * 0.40f, x + r * 0.5f, y + r * 0.22f, 1.0f);
}

void pilotLamp(juce::Graphics& g, float x, float y, Color col, bool on, float r = 9.0f) {
    g.setColour(juce::Colours::black);
    g.fillEllipse(x - r - 2, y - r - 2, (r + 2) * 2, (r + 2) * 2);
    const auto offColor = juce::Colour(0xff262b28);
    g.setGradientFill(juce::ColourGradient(on ? col.brighter(0.45f) : offColor,
                                           x - r / 3, y - r / 2,
                                           on ? col.darker(0.9f) : juce::Colour(0xff080b09),
                                           x + r, y + r, true));
    g.fillEllipse(x - r, y - r, r * 2, r * 2);
    g.setColour(juce::Colours::white.withAlpha(on ? 0.38f : 0.12f));
    g.fillEllipse(x - r * 0.5f, y - r * 0.7f, r * 0.52f, r * 0.42f);
}

void ledSegment(juce::Graphics& g, Rect r, Color color, bool lit) {
    g.setColour(juce::Colour(0xff060908));
    g.fillRoundedRectangle(r.expanded(0.9f, 0.65f), 1.1f);
    Color dark = color.darker(1.8f).withAlpha(0.27f);
    Color light = lit ? color.brighter(0.30f) : dark;
    g.setGradientFill(juce::ColourGradient(light, r.getX(), r.getY(),
                                           lit ? color.darker(0.30f) : dark.darker(0.4f),
                                           r.getRight(), r.getBottom(), false));
    g.fillRect(r);
    if (lit) {
        g.setColour(juce::Colours::white.withAlpha(0.40f));
        g.fillRect(r.getX() + 1, r.getY(), r.getWidth() - 2, 1.15f);
    }
}

Color segmentColor(int db) {
    if (db >= -8) return hot;
    if (db >= -31) return amber;
    return green;
}
} // namespace

void DioGainHardwareButton::paintButton(juce::Graphics& g, bool isOver, bool isDown) {
    auto r = getLocalBounds().toFloat().reduced(1.0f, 1.0f);
    const bool active = getToggleState();
    const bool pressed = isDown || active;
    const auto top = pressed ? Color(0xff353a3d) : Color(0xff92999b);
    const auto bottom = pressed ? Color(0xff101416) : Color(0xff474e52);
    bevel(g, r, 4.0f, isOver ? top.brighter(0.08f) : top, bottom, pressed);
    g.setColour(juce::Colours::white.withAlpha(pressed ? 0.015f : 0.1f));
    g.fillRoundedRectangle(r.reduced(3.5f).removeFromTop(4.0f), 1.0f);
    if (getName() == "dmt-settings") {
        const auto cx = r.getCentreX(), cy = r.getCentreY();
        juce::Path nut;
        for (int n = 0; n < 6; ++n) {
            const float a = float(n) * juce::MathConstants<float>::twoPi / 6.0f - 0.52f;
            const float x = cx + 11.5f * std::cos(a);
            const float y = cy + 11.5f * std::sin(a);
            if (n == 0) nut.startNewSubPath(x, y); else nut.lineTo(x, y);
        }
        nut.closeSubPath();
        g.setColour(pressed ? ivory : Color(0xff20252a));
        g.fillPath(nut);
        g.setColour(Color(0xff8d999e));
        g.drawEllipse(cx-5.0f, cy-5.0f, 10.0f, 10.0f, 2.0f);
        return;
    }
    if (active) pilotLamp(g, r.getX() + 11.0f, r.getCentreY(), green, true, 3.0f);
    drawLabel(g, getButtonText(), r.getX() + (active ? 18.0f : 4.0f), r.getY() + (pressed ? 1 : 0),
         r.getWidth() - (active ? 20.0f : 8.0f), r.getHeight(), 11.0f,
         pressed ? ivory : Color(0xff131618), true, juce::Justification::centred);
}

DioGainAudioProcessorEditor::DioGainAudioProcessorEditor(DioGainAudioProcessor& p)
    : juce::AudioProcessorEditor(&p), processor_(p) {
    setOpaque(true);
    advanced_ = processor_.isAdvancedMode();
    scale_ = processor_.getUiScalePercent() / 100.0f;

    practicalButton_.setClickingTogglesState(false);
    advancedButton_.setClickingTogglesState(false);
    practicalButton_.onClick = [this] { advanced_ = false; processor_.setAdvancedMode(false); updateLayout(); };
    advancedButton_.onClick = [this] { advanced_ = true; processor_.setAdvancedMode(true); updateLayout(); };
    holdButton_.setClickingTogglesState(true);
    holdButton_.setToggleState(processor_.isPeakHoldEnabled(), juce::dontSendNotification);
    holdButton_.onClick = [this] {
        const auto enabled = holdButton_.getToggleState();
        processor_.setPeakHoldEnabled(enabled);
        holdButton_.setButtonText(enabled ? "HOLD ON" : "HOLD OFF");
    };
    resetButton_.onClick = [this] { processor_.requestReset(); };
    scaleButton_.setName("dmt-settings");
    scaleButton_.setButtonText("");
    scaleButton_.setTooltip("Settings / DMT");
    scaleButton_.onClick = [this] {
        juce::PopupMenu settings, scaleMenu;
        for (int n : { 75, 90, 100, 110, 125, 150, 175, 200 })
            scaleMenu.addItem(n, juce::String(n) + "%", true, processor_.getUiScalePercent() == n);
        settings.addSubMenu("Scale", scaleMenu);
        settings.addSeparator();
        settings.addItem(999, "About DioGain");
        juce::Component::SafePointer<DioGainAudioProcessorEditor> safe(this);
        settings.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&scaleButton_), [safe](int selected) {
            if (safe == nullptr) return;
            if (selected >= 75 && selected <= 200) {
                safe->processor_.setUiScalePercent(selected);
                safe->scale_ = selected / 100.0f;
                safe->updateLayout();
            } else if (selected == 999) {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon, "About DioGain",
                    "DioGain v1.2.0 - Analog Red Edition\n"
                    "Input level analyzer / RMS & Peak\n"
                    "Developed by Dioalex Music Tools");
            }
        });
    };
    addAndMakeVisible(practicalButton_);
    addAndMakeVisible(advancedButton_);
    addAndMakeVisible(holdButton_);
    addAndMakeVisible(resetButton_);
    addAndMakeVisible(scaleButton_);
    updateLayout();
    startTimerHz(30);
}

void DioGainAudioProcessorEditor::updateModeButtons() {
    practicalButton_.setToggleState(!advanced_, juce::dontSendNotification);
    advancedButton_.setToggleState(advanced_, juce::dontSendNotification);
    scaleButton_.setButtonText("");
    holdButton_.setButtonText(processor_.isPeakHoldEnabled() ? "HOLD ON" : "HOLD OFF");
    holdButton_.setVisible(advanced_);
    resetButton_.setVisible(advanced_);
    scaleButton_.setVisible(true);
}

void DioGainAudioProcessorEditor::updateLayout() {
    updateModeButtons();
    setSize(juce::roundToInt((advanced_ ? advancedWidth : practicalWidth) * scale_),
            juce::roundToInt(baseHeight * scale_));
    resized();
    repaint();
}

void DioGainAudioProcessorEditor::resized() {
    const auto s = scale_;
    const float right = advanced_ ? advancedWidth : practicalWidth;
    practicalButton_.setBounds(juce::roundToInt((advanced_ ? right - 288 : 176) * s),
                               juce::roundToInt(59 * s), juce::roundToInt(89 * s), juce::roundToInt(33 * s));
    advancedButton_.setBounds(juce::roundToInt((advanced_ ? right - 194 : 271) * s),
                              juce::roundToInt(59 * s), juce::roundToInt(95 * s), juce::roundToInt(33 * s));
    holdButton_.setBounds(juce::roundToInt(417 * s), juce::roundToInt(530 * s),
                           juce::roundToInt(199 * s), juce::roundToInt(49 * s));
    resetButton_.setBounds(juce::roundToInt(637 * s), juce::roundToInt(530 * s),
                            juce::roundToInt(199 * s), juce::roundToInt(49 * s));
    scaleButton_.setBounds(juce::roundToInt((right - 63) * s), juce::roundToInt(17 * s),
                            juce::roundToInt(42 * s), juce::roundToInt(39 * s));
}

void DioGainAudioProcessorEditor::timerCallback() {
    reading_ = processor_.getReading();
    const auto held = processor_.isPeakHoldEnabled();
    if (holdButton_.getToggleState() != held) {
        holdButton_.setToggleState(held, juce::dontSendNotification);
        holdButton_.setButtonText(held ? "HOLD ON" : "HOLD OFF");
    }
    const bool newAdvanced = processor_.isAdvancedMode();
    const float newScale = processor_.getUiScalePercent() / 100.0f;
    if (advanced_ != newAdvanced || std::abs(scale_ - newScale) > 0.001f) {
        advanced_ = newAdvanced;
        scale_ = newScale;
        updateLayout();
        return;
    }
    repaint();
}

juce::Colour DioGainAudioProcessorEditor::levelColor(diogain::LevelStatus st) {
    switch (st) {
        case diogain::LevelStatus::optimal: return green;
        case diogain::LevelStatus::acceptable: return turquoise;
        case diogain::LevelStatus::low: return Color(0xff8bb8d1);
        case diogain::LevelStatus::high: return amber;
        default: return muted;
    }
}

juce::String DioGainAudioProcessorEditor::levelText(diogain::LevelStatus st) {
    switch (st) {
        case diogain::LevelStatus::optimal: return "OPTIMO";
        case diogain::LevelStatus::acceptable: return "ACEPTABLE";
        case diogain::LevelStatus::low: return "BAJO - SUBE GANANCIA";
        case diogain::LevelStatus::high: return "ALTO - BAJA GANANCIA";
        default: return "SIN SENAL";
    }
}

juce::String DioGainAudioProcessorEditor::formatDb(float db) {
    return db <= diogain::floorDb + 0.1f ? "--" : juce::String(db, 1);
}

void DioGainAudioProcessorEditor::drawChassis(juce::Graphics& g, Rect r) const {
    bevel(g, r, 12.0f, Color(0xff8b2832), Color(0xff2a070c));
    // The owner's original red brushed-metal texture is embedded in the VST3.
    static const auto metal = juce::ImageCache::getFromMemory(
        BinaryData::DioGain_Red_Metal_png, BinaryData::DioGain_Red_Metal_pngSize);
    if (metal.isValid()) {
        const auto inner = r.reduced(4.0f);
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(inner, 9.0f);
        g.reduceClipRegion(clip);
        g.drawImage(metal, juce::roundToInt(inner.getX()), juce::roundToInt(inner.getY()),
                    juce::roundToInt(inner.getWidth()), juce::roundToInt(inner.getHeight()),
                    0, 0, metal.getWidth(), metal.getHeight());
        g.setColour(juce::Colours::black.withAlpha(0.26f));
        g.fillRect(inner);
        g.restoreState();
    }
    g.setColour(Color(0xffadb0ad).withAlpha(0.3f));
    g.drawRoundedRectangle(r.reduced(3.5f), 9.0f, 0.9f);
    screw(g, r.getX() + 17, r.getY() + 17, 9);
    screw(g, r.getRight() - 17, r.getY() + 17, 9);
    screw(g, r.getX() + 17, r.getBottom() - 17, 9);
    screw(g, r.getRight() - 17, r.getBottom() - 17, 9);
}

void DioGainAudioProcessorEditor::drawHeader(juce::Graphics& g) const {
    const float w = advanced_ ? advancedWidth : practicalWidth;
    // Embossed nameplate, independent original identity.
    bevel(g, { 33, 20, 54, 58 }, 5, Color(0xff6b1b23), Color(0xff200a0e));
    static const auto logo = juce::ImageCache::getFromMemory(
        BinaryData::DMT_Icon_png, BinaryData::DMT_Icon_pngSize);
    if (logo.isValid())
        g.drawImage(logo, 37, 24, 46, 48, 0, 0, logo.getWidth(), logo.getHeight());
    drawLabel(g, "DioGAIN", 99, 19, 310, 45, 33, ivory, true);
    drawLabel(g, advanced_ ? "DIOALEX MUSIC TOOLS  /  INPUT LEVEL ANALYZER" : "DIOALEX MUSIC TOOLS",
         100, advanced_ ? 60.0f : 91.0f, advanced_ ? 440.0f : 265.0f,
         16, 9.2f, muted, true);
    if (advanced_) {
        static const auto brand = juce::ImageCache::getFromMemory(
            BinaryData::DMT_Logo_png, BinaryData::DMT_Logo_pngSize);
        if (brand.isValid())
            g.drawImage(brand, 573, 8, 223, 53, 0, 0, brand.getWidth(), brand.getHeight());
    }
    g.setColour(Color(0xffaab0af).withAlpha(0.38f));
    g.drawHorizontalLine(109, 30, w - 30);
    drawLabel(g, "MODE", advanced_ ? w - 344 : 127, 63, 45, 26, 10, ivory, true);
}

void DioGainAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(bg);
    g.saveState();
    g.addTransform(juce::AffineTransform::scale(scale_));
    const float w = advanced_ ? advancedWidth : practicalWidth;
    drawChassis(g, { 2, 2, w - 4, baseHeight - 4 });
    drawHeader(g);
    drawMeter(g, { 25, 133, 340, 587 }, reading_);
    if (advanced_) drawAdvancedPanel(g, reading_);
    drawLabel(g, "DIOGAIN  •  V1.2  •  ZERO LATENCY  •  MONITOR ONLY",
         35, 724, w - 70, 19, 9.8f, Color(0xff9ea49d), true,
         juce::Justification::centred);
    g.restoreState();
}

void DioGainAudioProcessorEditor::drawMeter(juce::Graphics& g, Rect frame,
                                              const diogain::MeterReading& reading) const {
    bevel(g, frame, 5.0f, Color(0xffa45762), Color(0xff42171d));
    inset(g, frame.reduced(7).withTrimmedTop(36).withTrimmedBottom(37), 5.0f);
    drawLabel(g, "INPUT / RMS", frame.getX() + 15, frame.getY() + 6, 209, 28,
         13.6f, Color(0xff131719), true);
    drawLabel(g, reading.channelCount == 2 ? "STEREO" : "MONO",
         frame.getRight() - 82, frame.getY() + 8, 66, 22, 10, Color(0xff343b3e), true,
         juce::Justification::centredRight);

    constexpr float top = 205.0f;
    constexpr float step = 10.0f;
    constexpr float firstBarX = 132.0f;
    constexpr float secondBarX = 236.0f;
    constexpr float barWidth = 69.0f;
    drawLabel(g, reading.channelCount == 2 ? "L" : "MIC", 133, 176, 68, 19, 11, muted,
         true, juce::Justification::centred);
    drawLabel(g, reading.channelCount == 2 ? "R" : "--", 237, 176, 68, 19, 11, muted,
         true, juce::Justification::centred);

    for (int db = 0; db >= -44; --db) {
        float y = top + (-db) * step;
        if (db % 4 == 0 || db == -14 || db == -16 || db == -18 || db == -20) {
            drawLabel(g, juce::String(db), 58, y - 4.0f, 49, 17, 10.6f,
                 (db >= -20 && db <= -14) ? green : Color(0xffaeb5a7),
                 db == -18 || db == -16, juce::Justification::centredRight);
        }
        for (int ch = 0; ch < 2; ++ch) {
            const bool active = reading.channelCount > ch;
            const bool lit = active && reading.channels[static_cast<std::size_t>(ch)].rmsDb >= db - 0.49f;
            ledSegment(g, { ch == 0 ? firstBarX : secondBarX, y, barWidth, 6.0f },
                       segmentColor(db), lit);
        }
    }
    // Two concentric etched brackets show tolerance and the exact target window.
    const float toleranceTop = top + 14 * step - 4.0f;
    const float toleranceHeight = 6 * step + 16.0f;
    g.setColour(green.withAlpha(0.40f));
    g.drawRoundedRectangle({ 124, toleranceTop, 189, toleranceHeight }, 3.5f, 1.0f);
    const float idealTop = top + 16 * step - 4.0f;
    g.setColour(green.withAlpha(0.90f));
    g.drawRoundedRectangle({ 127, idealTop, 183, 2 * step + 14.0f }, 3.0f, 1.55f);

    for (int ch = 0; ch < reading.channelCount && ch < 2; ++ch) {
        const auto db = reading.channels[static_cast<std::size_t>(ch)].peakHoldDb;
        if (db > -44.0f) {
            const float heldY = top + juce::jlimit(0.0f, 44.0f, -db) * step;
            const float bx = ch == 0 ? firstBarX : secondBarX;
            g.setColour(ivory);
            g.fillRect(bx - 2.0f, heldY - 1.7f, barWidth + 4, 2.2f);
        }
    }

    auto status = diogain::classifyLevel(reading.statusRmsDb());
    const bool clipped = reading.overs != 0;
    const auto color = clipped ? hot : levelColor(status);
    Rect statusBar { 38, 671, 314, 35 };
    bevel(g, statusBar, 4, Color(0xff343c3a), Color(0xff111714), true);
    pilotLamp(g, statusBar.getX() + 18, statusBar.getCentreY(), color,
              status != diogain::LevelStatus::noSignal || clipped, 6);
    drawLabel(g, "RMS " + formatDb(reading.statusRmsDb()) + " dBFS",
         statusBar.getX() + 32, statusBar.getY() + 4, 144, 26, 12.5f, ivory, true);
    drawLabel(g, clipped ? "CLIP" : levelText(status), statusBar.getX() + 170,
         statusBar.getY() + 4, 131, 26, 11.4f, color, true,
         juce::Justification::centredRight);
}

void DioGainAudioProcessorEditor::drawAdvancedPanel(juce::Graphics& g,
    const diogain::MeterReading& reading) const {
    auto state = diogain::classifyLevel(reading.statusRmsDb());
    const bool clipped = reading.overs != 0;
    const auto currentPeak = std::max(reading.channels[0].peakDb, reading.channels[1].peakDb);
    const bool hotPeak = currentPeak >= -6.0f;
    const auto statusColor = clipped ? hot : (hotPeak ? amber : levelColor(state));

    bevel(g, { 384, 133, 490, 229 }, 5, Color(0xff98434c), Color(0xff401920));
    inset(g, { 398, 147, 462, 198 }, 5);
    drawLabel(g, "RECORDING LEVEL", 418, 164, 300, 27, 13, Color(0xffc0c5bc), true);
    drawLabel(g, "RMS", 418, 202, 91, 26, 12, muted, true);
    drawLabel(g, formatDb(reading.statusRmsDb()), 417, 225, 271, 70, 57, ivory, true);
    drawLabel(g, "dBFS", 691, 255, 84, 34, 17, muted, true);
    g.setColour(statusColor.withAlpha(0.1f));
    g.fillRoundedRectangle({ 418, 299, 418, 37 }, 4);
    g.setColour(statusColor.withAlpha(0.48f));
    g.drawRoundedRectangle({ 418, 299, 418, 37 }, 4, 1.0f);
    pilotLamp(g, 438, 318, statusColor, state != diogain::LevelStatus::noSignal || clipped, 7.0f);
    drawLabel(g, clipped ? "CLIP DETECTADO" :
               hotPeak ? "PICO ALTO - CUIDADO" : levelText(state),
         458, 300, 369, 35, 18, statusColor, true);

    bevel(g, { 384, 374, 490, 225 }, 5, Color(0xff98434c), Color(0xff401920));
    inset(g, { 399, 388, 460, 125 }, 5);
    drawLabel(g, "PEAK / PEAK HOLD", 416, 393, 240, 21, 12.5f, ivory, true);
    drawLabel(g, reading.channelCount == 2 ? "LEFT" : "MIC", 417, 421, 133, 23, 10.5f, muted, true);
    drawLabel(g, "RIGHT", 630, 421, 132, 23, 10.5f, muted, true);
    drawLabel(g, formatDb(reading.channels[0].peakDb), 414, 449, 200, 46, 34, ivory, true);
    drawLabel(g, reading.channelCount == 2 ? formatDb(reading.channels[1].peakDb) : "--",
         625, 449, 169, 46, 34, ivory, true);
    pilotLamp(g, 825, 442, hot, clipped, 8);
    drawLabel(g, "OVER", 785, 453, 44, 18, 10, clipped ? hot : muted, true);
    const auto maxHold = std::max(reading.channels[0].peakHoldDb,
                                  reading.channels[1].peakHoldDb);
    drawLabel(g, "MAX " + formatDb(maxHold) + " dBFS", 416, 488, 250, 19,
         11.0f, muted, true);

    bevel(g, { 384, 611, 490, 105 }, 5, Color(0xff98434c), Color(0xff401920));
    inset(g, { 398, 623, 462, 78 }, 4);
    drawLabel(g, "TARGET WINDOW", 416, 631, 250, 22, 12.5f, muted, true);
    drawLabel(g, "-18 to -16 dBFS", 415, 654, 270, 31, 19, green, true);
    drawLabel(g, "TOLERANCE +/- 2 dB   /   -20 to -14 dBFS", 644, 654, 194, 30,
         10.5f, muted, true, juce::Justification::centredRight);
}