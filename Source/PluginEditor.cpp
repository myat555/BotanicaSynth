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

        // Draw loop markers
        g.setColour(juce::Colour(0xff00ff88));
        g.drawVerticalLine(static_cast<int>(loopStartX), 0.0f, static_cast<float>(getHeight()));
        g.drawVerticalLine(static_cast<int>(loopEndX), 0.0f, static_cast<float>(getHeight()));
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
    if (sampleBuffer != nullptr && sampleBuffer->getNumSamples() > 0 && getWidth() > 0)
    {
        float position = juce::jlimit(0.0f, 1.0f, static_cast<float>(event.x) / getWidth());
        audioProcessor.triggerSample(position);
    }
}

void WaveformDisplay::mouseDrag(const juce::MouseEvent& event)
{
    auto* sampleBuffer = audioProcessor.getCurrentSample();
    if (sampleBuffer != nullptr && sampleBuffer->getNumSamples() > 0 && getWidth() > 0)
    {
        float position = juce::jlimit(0.0f, 1.0f, static_cast<float>(event.x) / getWidth());
        audioProcessor.triggerSample(position);
    }
}

void WaveformDisplay::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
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

    // Setup granular controls
    setupGranularControls();

    // Setup ADSR controls
    setupADSRControls();

    // Setup loop controls
    setupLoopControls();

    setSize (800, 800); // Increased height for all controls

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
    const int knobSize = 70;
    const int knobSpacing = 15;
    const int labelHeight = 20;

    // Top button area
    auto buttonArea = bounds.removeFromTop(50).reduced(margin);
    auto playButtonSize = buttonArea.getHeight();
    playPauseButton.setBounds(buttonArea.removeFromLeft(playButtonSize));
    buttonArea.removeFromLeft(10);
    loadButton.setBounds(buttonArea.removeFromLeft(120));
    buttonArea.removeFromLeft(20);
    granularModeButton.setBounds(buttonArea.removeFromLeft(90));
    buttonArea.removeFromLeft(20);
    adsrEnableButton.setBounds(buttonArea.removeFromLeft(80));
    buttonArea.removeFromLeft(20);
    loopEnableButton.setBounds(buttonArea.removeFromLeft(110));

    // Waveform area - reduced height to make room for controls
    auto waveformArea = bounds.removeFromTop(200);
    waveformDisplay.setBounds(waveformArea.reduced(margin));

    // Loop controls area (below waveform)
    auto loopArea = bounds.removeFromTop(60).reduced(margin);
    loopStartLabel.setBounds(loopArea.removeFromLeft(80));
    loopArea.removeFromLeft(5);
    loopStartSlider.setBounds(loopArea.removeFromLeft(250));
    loopArea.removeFromLeft(20);
    loopEndLabel.setBounds(loopArea.removeFromLeft(80));
    loopArea.removeFromLeft(5);
    loopEndSlider.setBounds(loopArea.removeFromLeft(250));

    // Granular controls section
    auto granularSection = bounds.removeFromTop(knobSize + labelHeight + 50).reduced(margin);

    // Granular knobs row
    auto granularRow = granularSection.removeFromTop(knobSize + labelHeight);
    int x = 0;

    grainSizeSlider.setBounds(x, 0, knobSize, knobSize);
    grainSizeLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    grainDensitySlider.setBounds(x, 0, knobSize, knobSize);
    grainDensityLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    grainPositionSlider.setBounds(x, 0, knobSize, knobSize);
    grainPositionLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    grainSpreadSlider.setBounds(x, 0, knobSize, knobSize);
    grainSpreadLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    grainPitchSlider.setBounds(x, 0, knobSize, knobSize);
    grainPitchLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);

    // Granular toggle buttons
    auto granularToggles = granularSection.removeFromTop(30);
    freezeButton.setBounds(granularToggles.removeFromLeft(80));
    granularToggles.removeFromLeft(20);
    reverseButton.setBounds(granularToggles.removeFromLeft(80));

    // ADSR controls section
    auto adsrSection = bounds.removeFromTop(knobSize + labelHeight + 20).reduced(margin);
    x = 0;

    attackSlider.setBounds(x, 0, knobSize, knobSize);
    attackLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    decaySlider.setBounds(x, 0, knobSize, knobSize);
    decayLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    sustainSlider.setBounds(x, 0, knobSize, knobSize);
    sustainLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
    x += knobSize + knobSpacing;

    releaseSlider.setBounds(x, 0, knobSize, knobSize);
    releaseLabel.setBounds(x, knobSize + 5, knobSize, labelHeight);
}

void BotanicaSynthAudioProcessorEditor::timerCallback()
{
    waveformDisplay.updatePlayheadPosition();

    playPauseButton.setIsPlaying(audioProcessor.isPlaying());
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

void BotanicaSynthAudioProcessorEditor::setupADSRControls()
{
    // ADSR Enable Toggle
    adsrEnableButton.setButtonText("ADSR");
    adsrEnableButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    adsrEnableButton.onStateChange = [this] {
        audioProcessor.setADSREnabled(adsrEnableButton.getToggleState());
    };
    addAndMakeVisible(adsrEnableButton);

    // Attack Slider (0.1ms - 5000ms)
    attackSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    attackSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    attackSlider.setRange(0.1, 5000.0, 0.1);
    attackSlider.setValue(10.0);
    attackSlider.setSkewFactorFromMidPoint(100.0);
    attackSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00ff88));
    attackSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    attackSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    attackSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    attackSlider.onValueChange = [this] {
        audioProcessor.setAttack(static_cast<float>(attackSlider.getValue()));
    };
    addAndMakeVisible(attackSlider);

    attackLabel.setText("Attack", juce::dontSendNotification);
    attackLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    attackLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(attackLabel);

    // Decay Slider (0.1ms - 5000ms)
    decaySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    decaySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    decaySlider.setRange(0.1, 5000.0, 0.1);
    decaySlider.setValue(100.0);
    decaySlider.setSkewFactorFromMidPoint(100.0);
    decaySlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00ff88));
    decaySlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    decaySlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    decaySlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    decaySlider.onValueChange = [this] {
        audioProcessor.setDecay(static_cast<float>(decaySlider.getValue()));
    };
    addAndMakeVisible(decaySlider);

    decayLabel.setText("Decay", juce::dontSendNotification);
    decayLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    decayLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(decayLabel);

    // Sustain Slider (0.0 - 1.0)
    sustainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    sustainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    sustainSlider.setRange(0.0, 1.0, 0.01);
    sustainSlider.setValue(0.7);
    sustainSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00ff88));
    sustainSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    sustainSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    sustainSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    sustainSlider.onValueChange = [this] {
        audioProcessor.setSustain(static_cast<float>(sustainSlider.getValue()));
    };
    addAndMakeVisible(sustainSlider);

    sustainLabel.setText("Sustain", juce::dontSendNotification);
    sustainLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    sustainLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(sustainLabel);

    // Release Slider (0.1ms - 5000ms)
    releaseSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    releaseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    releaseSlider.setRange(0.1, 5000.0, 0.1);
    releaseSlider.setValue(200.0);
    releaseSlider.setSkewFactorFromMidPoint(100.0);
    releaseSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00ff88));
    releaseSlider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    releaseSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    releaseSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    releaseSlider.onValueChange = [this] {
        audioProcessor.setRelease(static_cast<float>(releaseSlider.getValue()));
    };
    addAndMakeVisible(releaseSlider);

    releaseLabel.setText("Release", juce::dontSendNotification);
    releaseLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    releaseLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(releaseLabel);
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
