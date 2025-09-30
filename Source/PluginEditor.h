/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class ModernPlayPauseButton : public juce::Component
{
public:
    ModernPlayPauseButton();
    ~ModernPlayPauseButton() override;

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    void setIsPlaying(bool playing);
    bool getIsPlaying() const { return isPlaying; }

    std::function<void()> onClick;

private:
    bool isPlaying = false;
    bool isHovered = false;
    bool isPressed = false;

    void drawPlayIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour);
    void drawPauseIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModernPlayPauseButton)
};

//==============================================================================
class ModernStopButton : public juce::Component
{
public:
    ModernStopButton();
    ~ModernStopButton() override;

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    std::function<void()> onClick;

private:
    bool isHovered = false;
    bool isPressed = false;

    void drawStopIcon(juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModernStopButton)
};

//==============================================================================
class WaveformDisplay : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    WaveformDisplay(BotanicaSynthAudioProcessor& processor);
    ~WaveformDisplay() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void loadFile();
    void generateWaveform();
    void updatePlayheadPosition();
    void drawGrid(juce::Graphics& g);

private:
    BotanicaSynthAudioProcessor& audioProcessor;
    juce::Path waveformPath;
    float playheadPosition = 0.0f;
    float lastDrawnPlayheadPosition = -1.0f;
    std::unique_ptr<juce::FileChooser> fileChooser;
    bool waveformNeedsUpdate = true;
    bool isDragHover = false;

    // Loop handle interaction
    enum class DragTarget { None, LoopStart, LoopEnd, Playhead };
    DragTarget currentDragTarget = DragTarget::None;
    DragTarget hoveredHandle = DragTarget::None;
    const int handleHitWidth = 8; // Pixels on each side of handle line for hit detection

    bool isNearLoopStart(int mouseX) const;
    bool isNearLoopEnd(int mouseX) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};

//==============================================================================
/**
*/
class BotanicaSynthAudioProcessorEditor  : public juce::AudioProcessorEditor, public juce::Timer, public juce::KeyListener
{
public:
    BotanicaSynthAudioProcessorEditor (BotanicaSynthAudioProcessor&);
    ~BotanicaSynthAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

private:
    void setupGranularControls();
    BotanicaSynthAudioProcessor& audioProcessor;

    WaveformDisplay waveformDisplay;
    juce::TextButton loadButton;
    ModernPlayPauseButton playPauseButton;
    ModernStopButton stopButton;

    // Granular controls
    juce::Slider grainSizeSlider;
    juce::Slider grainDensitySlider;
    juce::Slider grainPositionSlider;
    juce::Slider grainSpreadSlider;
    juce::Slider grainPitchSlider;
    juce::ToggleButton granularModeButton;
    juce::ToggleButton freezeButton;
    juce::ToggleButton reverseButton;

    juce::Label grainSizeLabel, grainDensityLabel, grainPositionLabel;
    juce::Label grainSpreadLabel, grainPitchLabel;

    // Dry/Wet and Master controls
    juce::Slider dryWetSlider;
    juce::Slider masterGainSlider;
    juce::Label dryWetLabel, masterGainLabel;

    // Loop region controls
    juce::Slider loopStartSlider;
    juce::Slider loopEndSlider;
    juce::ToggleButton loopEnableButton;

    juce::Label loopStartLabel, loopEndLabel;

    void setupMasterControls();
    void setupLoopControls();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BotanicaSynthAudioProcessorEditor)
};
