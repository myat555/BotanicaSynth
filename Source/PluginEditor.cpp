/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
ModernPlayPauseButton::ModernPlayPauseButton()
{
    setInterceptsMouseClicks(true, false);
}

ModernPlayPauseButton::~ModernPlayPauseButton()
{
}

void ModernPlayPauseButton::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background circle - updated to match reference design
    juce::Colour bgColour;
    if (isPressed)
        bgColour = juce::Colour(0xff00aaff).darker(0.3f);
    else if (isHovered)
        bgColour = juce::Colour(0xff00aaff).brighter(0.2f);
    else
        bgColour = juce::Colour(0xff2a2a2a); // Dark grey when not active

    // Use bright blue when playing
    if (isPlaying)
        bgColour = juce::Colour(0xff00aaff);

    g.setColour(bgColour);
    g.fillEllipse(bounds);

    // Border
    g.setColour(isPlaying ? juce::Colour(0xff0088cc) : juce::Colour(0xff3a3a3a));
    g.drawEllipse(bounds, 1.0f);

    // Icon area (slightly smaller than button)
    auto iconBounds = bounds.reduced(bounds.getWidth() * 0.25f);
    juce::Colour iconColour = juce::Colours::white;

    if (isPlaying)
        drawPauseIcon(g, iconBounds, iconColour);
    else
        drawPlayIcon(g, iconBounds, iconColour);
}

void ModernPlayPauseButton::drawPlayIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour)
{
    g.setColour(colour);

    juce::Path playPath;
    auto center = bounds.getCentre();
    auto size = bounds.getWidth() * 0.6f;

    // Create triangle for play icon
    playPath.addTriangle(center.x - size * 0.3f, center.y - size * 0.4f,
                        center.x - size * 0.3f, center.y + size * 0.4f,
                        center.x + size * 0.4f, center.y);

    g.fillPath(playPath);
}

void ModernPlayPauseButton::drawPauseIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour)
{
    g.setColour(colour);

    auto center = bounds.getCentre();
    auto size = bounds.getWidth() * 0.5f;
    auto barWidth = size * 0.25f;
    auto barHeight = size * 0.8f;
    auto spacing = size * 0.2f;

    // Left bar
    g.fillRect(center.x - spacing - barWidth, center.y - barHeight * 0.5f, barWidth, barHeight);
    // Right bar
    g.fillRect(center.x + spacing, center.y - barHeight * 0.5f, barWidth, barHeight);
}

void ModernPlayPauseButton::mouseEnter(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isHovered = true;
    repaint();
}

void ModernPlayPauseButton::mouseExit(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isHovered = false;
    isPressed = false;
    repaint();
}

void ModernPlayPauseButton::mouseDown(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isPressed = true;
    repaint();
}

void ModernPlayPauseButton::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isPressed = false;
    repaint();

    if (isHovered && onClick)
        onClick();
}

void ModernPlayPauseButton::setIsPlaying(bool playing)
{
    if (isPlaying != playing)
    {
        isPlaying = playing;
        repaint();
    }
}

//==============================================================================
ModernStopButton::ModernStopButton()
{
    setInterceptsMouseClicks(true, false);
}

ModernStopButton::~ModernStopButton()
{
}

void ModernStopButton::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background circle
    juce::Colour bgColour;
    if (isPressed)
        bgColour = juce::Colour(0xffff6b35).darker(0.3f);
    else if (isHovered)
        bgColour = juce::Colour(0xffff6b35).brighter(0.2f);
    else
        bgColour = juce::Colour(0xff2a2a2a); // Dark grey when not active

    g.setColour(bgColour);
    g.fillEllipse(bounds);

    // Border
    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawEllipse(bounds, 1.0f);

    // Icon area (slightly smaller than button)
    auto iconBounds = bounds.reduced(bounds.getWidth() * 0.25f);
    juce::Colour iconColour = juce::Colours::white;

    drawStopIcon(g, iconBounds, iconColour);
}

void ModernStopButton::drawStopIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour)
{
    g.setColour(colour);

    auto center = bounds.getCentre();
    auto size = bounds.getWidth() * 0.6f;

    // Draw square for stop icon
    g.fillRect(center.x - size * 0.4f, center.y - size * 0.4f, size * 0.8f, size * 0.8f);
}

void ModernStopButton::mouseEnter(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isHovered = true;
    repaint();
}

void ModernStopButton::mouseExit(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isHovered = false;
    isPressed = false;
    repaint();
}

void ModernStopButton::mouseDown(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isPressed = true;
    repaint();
}

void ModernStopButton::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    isPressed = false;
    repaint();

    if (isHovered && onClick)
        onClick();
}

//==============================================================================
WaveformDisplay::WaveformDisplay(BotanicaSynthAudioProcessor& processor)
    : audioProcessor(processor)
{
    setInterceptsMouseClicks(true, false);
}

WaveformDisplay::~WaveformDisplay()
{
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    // Dark background similar to reference
    auto bgColour = juce::Colour(0xff1a1a1a); // Dark grey-black
    if (isDragHover)
        g.fillAll(bgColour.brighter(0.1f));
    else
        g.fillAll(bgColour);

    // Draw subtle grid lines
    drawGrid(g);

    if (waveformNeedsUpdate)
    {
        generateWaveform();
        waveformNeedsUpdate = false;
        lastDrawnPlayheadPosition = -1.0f;
    }

    if (waveformPath.isEmpty())
    {
        g.setColour(juce::Colour(0xff666666)); // Muted grey text
        g.setFont(juce::Font("Arial", 13.0f, juce::Font::plain));
        g.drawFittedText("No sample loaded - Drop audio file here or click 'Load Sample'", getLocalBounds(), juce::Justification::centred, 1);
        return;
    }

    // Blue waveform similar to reference - bright cyan-blue
    g.setColour(juce::Colour(0xff00aaff));
    g.strokePath(waveformPath, juce::PathStrokeType(1.5f));

    // Loop region visualization
    if (audioProcessor.getLoopEnabled() && audioProcessor.getSampleLength() > 0)
    {
        float loopStartX = audioProcessor.getLoopStart() * getWidth();
        float loopEndX = audioProcessor.getLoopEnd() * getWidth();

        // Draw loop region background
        g.setColour(juce::Colour(0xff00aaff).withAlpha(0.1f));
        g.fillRect(loopStartX, 0.0f, loopEndX - loopStartX, static_cast<float>(getHeight()));

        // Draw loop markers with thicker lines when hovered
        bool loopStartHovered = (hoveredHandle == DragTarget::LoopStart);
        bool loopEndHovered = (hoveredHandle == DragTarget::LoopEnd);

        // Loop start marker
        g.setColour(loopStartHovered ? juce::Colour(0xffffffff) : juce::Colour(0xff00ff88));
        float lineThickness = loopStartHovered ? 3.0f : 2.0f;
        g.drawLine(loopStartX, 0.0f, loopStartX, static_cast<float>(getHeight()), lineThickness);

        // Loop end marker
        g.setColour(loopEndHovered ? juce::Colour(0xffffffff) : juce::Colour(0xff00ff88));
        lineThickness = loopEndHovered ? 3.0f : 2.0f;
        g.drawLine(loopEndX, 0.0f, loopEndX, static_cast<float>(getHeight()), lineThickness);
    }

    // Playhead line
    if (audioProcessor.getSampleLength() > 0)
    {
        float currentPlayheadX = playheadPosition * getWidth();
        if (audioProcessor.isPlaying())
        {
            g.setColour(juce::Colour(0xffff6b35)); // Orange-red for playing
        }
        else
        {
            g.setColour(juce::Colour(0xffff6b35).withAlpha(0.7f)); // Dimmer when paused
        }
        g.drawVerticalLine(static_cast<int>(currentPlayheadX), 0.0f, static_cast<float>(getHeight()));
        lastDrawnPlayheadPosition = playheadPosition;
    }

    // Drag hover border
    if (isDragHover)
    {
        g.setColour(juce::Colour(0xff00aaff).withAlpha(0.5f));
        g.drawRect(getLocalBounds(), 2);
    }
}

void WaveformDisplay::resized()
{
    waveformNeedsUpdate = true;
}

void WaveformDisplay::mouseDown(const juce::MouseEvent& event)
{
    auto* sampleBuffer = audioProcessor.getCurrentSample();
    if (sampleBuffer == nullptr || sampleBuffer->getNumSamples() == 0 || getWidth() == 0)
        return;

    // Check if clicking near loop handles when loop is enabled
    if (audioProcessor.getLoopEnabled())
    {
        if (isNearLoopStart(event.x))
        {
            currentDragTarget = DragTarget::LoopStart;
            return;
        }
        else if (isNearLoopEnd(event.x))
        {
            currentDragTarget = DragTarget::LoopEnd;
            return;
        }
    }

    // Otherwise, trigger playback at clicked position
    currentDragTarget = DragTarget::Playhead;
    float position = juce::jlimit(0.0f, 1.0f, static_cast<float>(event.x) / getWidth());
    audioProcessor.triggerSample(position);
}

void WaveformDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (getWidth() == 0)
        return;

    float position = juce::jlimit(0.0f, 1.0f, static_cast<float>(event.x) / getWidth());

    if (currentDragTarget == DragTarget::LoopStart)
    {
        audioProcessor.setLoopStart(position);
        repaint();
    }
    else if (currentDragTarget == DragTarget::LoopEnd)
    {
        audioProcessor.setLoopEnd(position);
        repaint();
    }
    else if (currentDragTarget == DragTarget::Playhead)
    {
        // Continue scrubbing playback position
        audioProcessor.triggerSample(position);
    }
}

void WaveformDisplay::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    currentDragTarget = DragTarget::None;
}

void WaveformDisplay::mouseMove(const juce::MouseEvent& event)
{
    if (!audioProcessor.getLoopEnabled())
    {
        if (hoveredHandle != DragTarget::None)
        {
            hoveredHandle = DragTarget::None;
            repaint();
        }
        return;
    }

    // Check if hovering over loop handles
    DragTarget newHovered = DragTarget::None;

    if (isNearLoopStart(event.x))
        newHovered = DragTarget::LoopStart;
    else if (isNearLoopEnd(event.x))
        newHovered = DragTarget::LoopEnd;

    if (newHovered != hoveredHandle)
    {
        hoveredHandle = newHovered;
        repaint();

        // Change cursor when hovering over handles
        if (hoveredHandle != DragTarget::None)
            setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
        else
            setMouseCursor(juce::MouseCursor::NormalCursor);
    }
}

bool WaveformDisplay::isNearLoopStart(int mouseX) const
{
    if (!audioProcessor.getLoopEnabled() || audioProcessor.getSampleLength() == 0)
        return false;

    float loopStartX = audioProcessor.getLoopStart() * getWidth();
    return std::abs(mouseX - loopStartX) <= handleHitWidth;
}

bool WaveformDisplay::isNearLoopEnd(int mouseX) const
{
    if (!audioProcessor.getLoopEnabled() || audioProcessor.getSampleLength() == 0)
        return false;

    float loopEndX = audioProcessor.getLoopEnd() * getWidth();
    return std::abs(mouseX - loopEndX) <= handleHitWidth;
}

void WaveformDisplay::loadFile()
{
    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser = std::make_unique<juce::FileChooser>("Select a sample to load...",
                                                      juce::File{},
                                                      "*.wav;*.mp3;*.aif;*.aiff;*.flac");

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file.existsAsFile())
        {
            audioProcessor.loadSample(file);
            waveformNeedsUpdate = true;
            repaint();
        }
    });
}

void WaveformDisplay::generateWaveform()
{
    waveformPath.clear();

    auto* sampleBuffer = audioProcessor.getCurrentSample();
    if (sampleBuffer == nullptr || sampleBuffer->getNumSamples() == 0)
        return;

    auto bounds = getLocalBounds().toFloat();
    auto numSamples = sampleBuffer->getNumSamples();
    auto numChannels = sampleBuffer->getNumChannels();

    if (numSamples > 0 && getWidth() > 0)
    {
        auto samplesPerPixel = juce::jmax(1, numSamples / getWidth());

        for (int x = 0; x < getWidth(); ++x)
        {
            float min = 0.0f, max = 0.0f;

            auto startSample = x * samplesPerPixel;
            auto endSample = juce::jmin(startSample + samplesPerPixel, numSamples);

            for (int sample = startSample; sample < endSample; ++sample)
            {
                for (int channel = 0; channel < numChannels; ++channel)
                {
                    auto value = sampleBuffer->getSample(channel, sample);
                    min = juce::jmin(min, value);
                    max = juce::jmax(max, value);
                }
            }

            auto y1 = bounds.getCentreY() - (max * bounds.getHeight() * 0.4f);
            auto y2 = bounds.getCentreY() - (min * bounds.getHeight() * 0.4f);

            if (x == 0)
                waveformPath.startNewSubPath(static_cast<float>(x), y1);
            else
                waveformPath.lineTo(static_cast<float>(x), y1);

            waveformPath.lineTo(static_cast<float>(x), y2);
        }
    }
}

void WaveformDisplay::updatePlayheadPosition()
{
    if (audioProcessor.getSampleLength() > 0 && isVisible())
    {
        float newPosition = audioProcessor.getCurrentPosition() / audioProcessor.getSampleLength();
        if (std::abs(newPosition - playheadPosition) > 0.005f)
        {
            playheadPosition = newPosition;
            repaint();
        }
    }
}

void WaveformDisplay::drawGrid(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    g.setColour(juce::Colour(0xff2a2a2a)); // Subtle grid lines

    // Vertical grid lines
    int numVerticalLines = 16; // Similar to reference
    for (int i = 1; i < numVerticalLines; ++i)
    {
        float x = (float(i) / numVerticalLines) * bounds.getWidth();
        g.drawVerticalLine(static_cast<int>(x), 0.0f, static_cast<float>(bounds.getHeight()));
    }

    // Horizontal grid lines
    int numHorizontalLines = 8;
    for (int i = 1; i < numHorizontalLines; ++i)
    {
        float y = (float(i) / numHorizontalLines) * bounds.getHeight();
        g.drawHorizontalLine(static_cast<int>(y), 0.0f, static_cast<float>(bounds.getWidth()));
    }

    // Center line slightly more prominent
    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawHorizontalLine(bounds.getHeight() / 2, 0.0f, static_cast<float>(bounds.getWidth()));
}

bool WaveformDisplay::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& filename : files)
    {
        if (filename.endsWithIgnoreCase(".wav") ||
            filename.endsWithIgnoreCase(".mp3") ||
            filename.endsWithIgnoreCase(".aif") ||
            filename.endsWithIgnoreCase(".aiff") ||
            filename.endsWithIgnoreCase(".flac") ||
            filename.endsWithIgnoreCase(".ogg"))
        {
            return true;
        }
    }
    return false;
}

void WaveformDisplay::fileDragEnter(const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused(files, x, y);
    isDragHover = true;
    repaint();
}

void WaveformDisplay::fileDragExit(const juce::StringArray& files)
{
    juce::ignoreUnused(files);
    isDragHover = false;
    repaint();
}

void WaveformDisplay::filesDropped(const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused(x, y);
    isDragHover = false;

    if (files.size() > 0)
    {
        juce::File file(files[0]);
        if (file.existsAsFile())
        {
            audioProcessor.loadSample(file);
            waveformNeedsUpdate = true;
            repaint();
        }
    }
}

//==============================================================================
BotanicaSynthAudioProcessorEditor::BotanicaSynthAudioProcessorEditor (BotanicaSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), waveformDisplay(p)
{
    addAndMakeVisible(waveformDisplay);

    loadButton.setButtonText("Load Sample");
    loadButton.onClick = [this] { waveformDisplay.loadFile(); };

    // Style the load button to match dark theme
    loadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2a2a));
    loadButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff3a3a3a));
    loadButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffcccccc));
    loadButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));

    addAndMakeVisible(loadButton);

    playPauseButton.onClick = [this] { audioProcessor.togglePlayback(); };
    addAndMakeVisible(playPauseButton);

    stopButton.onClick = [this] { audioProcessor.stopPlayback(); };
    addAndMakeVisible(stopButton);

    // Setup granular controls
    setupGranularControls();

    // Setup Dry/Wet and Master Gain controls
    setupMasterControls();

    // Setup loop controls
    setupLoopControls();

    setSize (800, 550); // Compact size without ADSR

    addKeyListener(this);
    setWantsKeyboardFocus(true);

    startTimerHz(30);
}

BotanicaSynthAudioProcessorEditor::~BotanicaSynthAudioProcessorEditor()
{
    removeKeyListener(this);
    stopTimer();
}

//==============================================================================
void BotanicaSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Dark background to match reference design
    g.fillAll(juce::Colour(0xff0d0d0d)); // Very dark background
}

void BotanicaSynthAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    const int margin = 10;
    const int knobWidth = 70;  // Width for each knob column (knob + textbox)
    const int knobSpacing = 5;
    const int labelHeight = 18;

    // Top button area
    auto buttonArea = bounds.removeFromTop(50).reduced(margin);
    auto playButtonSize = buttonArea.getHeight();
    playPauseButton.setBounds(buttonArea.removeFromLeft(playButtonSize));
    buttonArea.removeFromLeft(5);
    stopButton.setBounds(buttonArea.removeFromLeft(playButtonSize));
    buttonArea.removeFromLeft(10);
    loadButton.setBounds(buttonArea.removeFromLeft(120));
    buttonArea.removeFromLeft(20);
    granularModeButton.setBounds(buttonArea.removeFromLeft(90));
    buttonArea.removeFromLeft(20);
    loopEnableButton.setBounds(buttonArea.removeFromLeft(110));

    // Waveform area
    auto waveformArea = bounds.removeFromTop(250);
    waveformDisplay.setBounds(waveformArea.reduced(margin));

    // Loop controls area (below waveform)
    auto loopArea = bounds.removeFromTop(40).reduced(margin);
    loopStartLabel.setBounds(loopArea.removeFromLeft(80));
    loopArea.removeFromLeft(5);
    loopStartSlider.setBounds(loopArea.removeFromLeft(250));
    loopArea.removeFromLeft(20);
    loopEndLabel.setBounds(loopArea.removeFromLeft(80));
    loopArea.removeFromLeft(5);
    loopEndSlider.setBounds(loopArea.removeFromLeft(250));

    bounds.removeFromTop(10); // spacing

    // Granular controls section
    auto granularSection = bounds.removeFromTop(130).reduced(margin);

    // Granular knobs - each knob column
    auto granularKnobs = granularSection.removeFromTop(105);

    auto col1 = granularKnobs.removeFromLeft(knobWidth);
    grainSizeSlider.setBounds(col1.removeFromTop(85));
    grainSizeLabel.setBounds(col1);
    granularKnobs.removeFromLeft(knobSpacing);

    auto col2 = granularKnobs.removeFromLeft(knobWidth);
    grainDensitySlider.setBounds(col2.removeFromTop(85));
    grainDensityLabel.setBounds(col2);
    granularKnobs.removeFromLeft(knobSpacing);

    auto col3 = granularKnobs.removeFromLeft(knobWidth);
    grainPositionSlider.setBounds(col3.removeFromTop(85));
    grainPositionLabel.setBounds(col3);
    granularKnobs.removeFromLeft(knobSpacing);

    auto col4 = granularKnobs.removeFromLeft(knobWidth);
    grainSpreadSlider.setBounds(col4.removeFromTop(85));
    grainSpreadLabel.setBounds(col4);
    granularKnobs.removeFromLeft(knobSpacing);

    auto col5 = granularKnobs.removeFromLeft(knobWidth);
    grainPitchSlider.setBounds(col5.removeFromTop(85));
    grainPitchLabel.setBounds(col5);

    granularKnobs.removeFromLeft(knobSpacing * 2); // Extra spacing

    // Dry/Wet knob
    auto col6 = granularKnobs.removeFromLeft(knobWidth);
    dryWetSlider.setBounds(col6.removeFromTop(85));
    dryWetLabel.setBounds(col6);

    granularKnobs.removeFromLeft(knobSpacing);

    // Master Gain knob
    auto col7 = granularKnobs.removeFromLeft(knobWidth);
    masterGainSlider.setBounds(col7.removeFromTop(85));
    masterGainLabel.setBounds(col7);

    // Granular toggle buttons
    granularSection.removeFromTop(5);
    auto granularToggles = granularSection;
    freezeButton.setBounds(granularToggles.removeFromLeft(80));
    granularToggles.removeFromLeft(20);
    reverseButton.setBounds(granularToggles.removeFromLeft(80));
}

void BotanicaSynthAudioProcessorEditor::timerCallback()
{
    waveformDisplay.updatePlayheadPosition();

    playPauseButton.setIsPlaying(audioProcessor.isPlaying());

    // Update loop sliders if they changed from waveform dragging
    loopStartSlider.setValue(audioProcessor.getLoopStart(), juce::dontSendNotification);
    loopEndSlider.setValue(audioProcessor.getLoopEnd(), juce::dontSendNotification);
}

bool BotanicaSynthAudioProcessorEditor::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    juce::ignoreUnused(originatingComponent);

    if (key.getKeyCode() == juce::KeyPress::spaceKey)
    {
        audioProcessor.togglePlayback();
        return true;
    }

    return false;
}

void BotanicaSynthAudioProcessorEditor::setupGranularControls()
{
    // Granular Mode Toggle
    granularModeButton.setButtonText("Granular");
    granularModeButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    granularModeButton.onStateChange = [this] {
        audioProcessor.setGranularMode(granularModeButton.getToggleState());
    };
    addAndMakeVisible(granularModeButton);

    // Grain Size Slider (10ms - 2000ms)
    grainSizeSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    grainSizeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    grainSizeSlider.setRange(10.0, 2000.0, 1.0);
    grainSizeSlider.setValue(100.0);
    grainSizeSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00aaff));
    grainSizeSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    grainSizeSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    grainSizeSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    grainSizeSlider.onValueChange = [this] {
        audioProcessor.setGrainSize(static_cast<float>(grainSizeSlider.getValue()));
    };
    addAndMakeVisible(grainSizeSlider);

    grainSizeLabel.setText("Size", juce::dontSendNotification);
    grainSizeLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    grainSizeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(grainSizeLabel);

    // Grain Density Slider (0.1 - 100 grains/sec)
    grainDensitySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    grainDensitySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    grainDensitySlider.setRange(0.1, 100.0, 0.1);
    grainDensitySlider.setValue(10.0);
    grainDensitySlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00aaff));
    grainDensitySlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    grainDensitySlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    grainDensitySlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    grainDensitySlider.onValueChange = [this] {
        audioProcessor.setGrainDensity(static_cast<float>(grainDensitySlider.getValue()));
    };
    addAndMakeVisible(grainDensitySlider);

    grainDensityLabel.setText("Density", juce::dontSendNotification);
    grainDensityLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    grainDensityLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(grainDensityLabel);

    // Grain Position Slider (0.0 - 1.0)
    grainPositionSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    grainPositionSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    grainPositionSlider.setRange(0.0, 1.0, 0.01);
    grainPositionSlider.setValue(0.5);
    grainPositionSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00aaff));
    grainPositionSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    grainPositionSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    grainPositionSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    grainPositionSlider.onValueChange = [this] {
        audioProcessor.setGrainPosition(static_cast<float>(grainPositionSlider.getValue()));
    };
    addAndMakeVisible(grainPositionSlider);

    grainPositionLabel.setText("Position", juce::dontSendNotification);
    grainPositionLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    grainPositionLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(grainPositionLabel);

    // Grain Spread Slider (0.0 - 1.0)
    grainSpreadSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    grainSpreadSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    grainSpreadSlider.setRange(0.0, 1.0, 0.01);
    grainSpreadSlider.setValue(0.1);
    grainSpreadSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00aaff));
    grainSpreadSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    grainSpreadSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    grainSpreadSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    grainSpreadSlider.onValueChange = [this] {
        audioProcessor.setGrainSpread(static_cast<float>(grainSpreadSlider.getValue()));
    };
    addAndMakeVisible(grainSpreadSlider);

    grainSpreadLabel.setText("Spread", juce::dontSendNotification);
    grainSpreadLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    grainSpreadLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(grainSpreadLabel);

    // Grain Pitch Slider (0.25 - 4.0 = +/-24 semitones)
    grainPitchSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    grainPitchSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    grainPitchSlider.setRange(0.25, 4.0, 0.01);
    grainPitchSlider.setValue(1.0);
    grainPitchSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00aaff));
    grainPitchSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    grainPitchSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    grainPitchSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    grainPitchSlider.onValueChange = [this] {
        audioProcessor.setGrainPitch(static_cast<float>(grainPitchSlider.getValue()));
    };
    addAndMakeVisible(grainPitchSlider);

    grainPitchLabel.setText("Pitch", juce::dontSendNotification);
    grainPitchLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    grainPitchLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(grainPitchLabel);

    // Freeze Toggle
    freezeButton.setButtonText("Freeze");
    freezeButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    freezeButton.onStateChange = [this] {
        audioProcessor.setFreeze(freezeButton.getToggleState());
    };
    addAndMakeVisible(freezeButton);

    // Reverse Toggle
    reverseButton.setButtonText("Reverse");
    reverseButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    reverseButton.onStateChange = [this] {
        audioProcessor.setGrainReverse(reverseButton.getToggleState());
    };
    addAndMakeVisible(reverseButton);
}

void BotanicaSynthAudioProcessorEditor::setupMasterControls()
{
    // Dry/Wet Slider (0.0 - 1.0)
    dryWetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    dryWetSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    dryWetSlider.setRange(0.0, 1.0, 0.01);
    dryWetSlider.setValue(1.0);
    dryWetSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffff6b35));
    dryWetSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    dryWetSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    dryWetSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    dryWetSlider.onValueChange = [this] {
        audioProcessor.setDryWet(static_cast<float>(dryWetSlider.getValue()));
    };
    addAndMakeVisible(dryWetSlider);

    dryWetLabel.setText("Dry/Wet", juce::dontSendNotification);
    dryWetLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    dryWetLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(dryWetLabel);

    // Master Gain Slider (-60dB to +12dB)
    masterGainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    masterGainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    masterGainSlider.setRange(-60.0, 12.0, 0.1);
    masterGainSlider.setValue(0.0);
    masterGainSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffff6b35));
    masterGainSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    masterGainSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    masterGainSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    masterGainSlider.setSkewFactorFromMidPoint(-12.0); // More resolution around 0dB
    masterGainSlider.onValueChange = [this] {
        audioProcessor.setMasterGain(static_cast<float>(masterGainSlider.getValue()));
    };
    addAndMakeVisible(masterGainSlider);

    masterGainLabel.setText("Gain", juce::dontSendNotification);
    masterGainLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    masterGainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(masterGainLabel);
}

void BotanicaSynthAudioProcessorEditor::setupLoopControls()
{
    // Loop Enable Toggle
    loopEnableButton.setButtonText("Loop Region");
    loopEnableButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    loopEnableButton.onStateChange = [this] {
        audioProcessor.setLoopEnabled(loopEnableButton.getToggleState());
    };
    addAndMakeVisible(loopEnableButton);

    // Loop Start Slider (0.0 - 1.0)
    loopStartSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    loopStartSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    loopStartSlider.setRange(0.0, 1.0, 0.001);
    loopStartSlider.setValue(0.0);
    loopStartSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xff00aaff));
    loopStartSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffff6b35));
    loopStartSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    loopStartSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    loopStartSlider.onValueChange = [this] {
        audioProcessor.setLoopStart(static_cast<float>(loopStartSlider.getValue()));
        loopEndSlider.setValue(audioProcessor.getLoopEnd(), juce::dontSendNotification);
    };
    addAndMakeVisible(loopStartSlider);

    loopStartLabel.setText("Loop Start", juce::dontSendNotification);
    loopStartLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    loopStartLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(loopStartLabel);

    // Loop End Slider (0.0 - 1.0)
    loopEndSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    loopEndSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    loopEndSlider.setRange(0.0, 1.0, 0.001);
    loopEndSlider.setValue(1.0);
    loopEndSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xff00aaff));
    loopEndSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffff6b35));
    loopEndSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    loopEndSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    loopEndSlider.onValueChange = [this] {
        audioProcessor.setLoopEnd(static_cast<float>(loopEndSlider.getValue()));
        loopStartSlider.setValue(audioProcessor.getLoopStart(), juce::dontSendNotification);
    };
    addAndMakeVisible(loopEndSlider);

    loopEndLabel.setText("Loop End", juce::dontSendNotification);
    loopEndLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    loopEndLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(loopEndLabel);
}
