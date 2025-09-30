/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class BotanicaSynthAudioProcessor  : public juce::AudioProcessor
                            #if JucePlugin_Enable_ARA
                             , public juce::AudioProcessorARAExtension
                            #endif
{
public:
    //==============================================================================
    BotanicaSynthAudioProcessor();
    ~BotanicaSynthAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double newSampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void loadSample(const juce::File& file);
    void triggerSample(float position);
    void stopPlayback();
    void togglePlayback();
    juce::AudioBuffer<float>* getCurrentSample() { return &sampleBuffer; }
    float getSampleLength() const { return static_cast<float>(sampleBuffer.getNumSamples()); }
    bool isPlaying() const { return playbackPosition >= 0; }
    float getPlaybackPosition() const { return static_cast<float>(playbackPosition); }
    float getCurrentPosition() const { return isPlaying() ? static_cast<float>(playbackPosition) : static_cast<float>(pausedPosition); }

    // Loop region parameters
    void setLoopStart(float position);
    void setLoopEnd(float position);
    void setLoopEnabled(bool enabled);
    float getLoopStart() const { return loopStart; }
    float getLoopEnd() const { return loopEnd; }
    bool getLoopEnabled() const { return loopEnabled; }

    // Granular synthesis parameters
    void setGrainSize(float sizeMs);
    void setGrainDensity(float density);
    void setGrainPosition(float position);
    void setGrainSpread(float spread);
    void setGrainPitch(float pitch);
    void setGrainReverse(bool reverse);
    void setFreeze(bool freeze);
    void setGranularMode(bool enabled);
    void setDryWet(float mix); // 0.0 = dry, 1.0 = wet

    float getGrainSize() const { return grainSizeMs; }
    float getGrainDensity() const { return grainDensity; }
    float getGrainPosition() const { return grainPosition; }
    float getGrainSpread() const { return grainSpread; }
    float getGrainPitch() const { return grainPitch; }
    bool getGrainReverse() const { return grainReverse; }
    bool getFreeze() const { return freeze; }
    bool getGranularMode() const { return granularMode; }
    float getDryWet() const { return dryWetMix; }

    // Master parameters
    void setMasterGain(float gainDb);
    float getMasterGain() const { return masterGainDb; }

    // ADSR Envelope parameters
    void setAttack(float attackMs);
    void setDecay(float decayMs);
    void setSustain(float sustainLevel);
    void setRelease(float releaseMs);
    void setADSREnabled(bool enabled);
    float getAttack() const { return attackMs; }
    float getDecay() const { return decayMs; }
    float getSustain() const { return sustainLevel; }
    float getRelease() const { return releaseMs; }
    bool getADSREnabled() const { return adsrEnabled; }

private:
    // Sample playback
    juce::AudioBuffer<float> sampleBuffer;
    double sampleRate = 44100.0;
    double playbackPosition = -1.0;
    double pausedPosition = 0.0;
    bool isLooping = false;
    juce::CriticalSection bufferLock;

    // Loop region
    float loopStart = 0.0f;    // Normalized 0-1
    float loopEnd = 1.0f;      // Normalized 0-1
    bool loopEnabled = false;

    // ADSR Envelope
    float attackMs = 10.0f;
    float decayMs = 100.0f;
    float sustainLevel = 0.7f;
    float releaseMs = 200.0f;
    bool adsrEnabled = false;

    // Envelope state
    enum class EnvelopePhase { Idle, Attack, Decay, Sustain, Release };
    EnvelopePhase envelopePhase = EnvelopePhase::Idle;
    double envelopeLevel = 0.0;
    double envelopeSampleCounter = 0.0;

    // Granular synthesis parameters
    float grainSizeMs = 100.0f;        // Grain size in milliseconds
    float grainDensity = 10.0f;        // Grains per second
    float grainPosition = 0.5f;        // Position in sample (0-1)
    float grainSpread = 0.1f;          // Position randomization
    float grainPitch = 1.0f;           // Pitch multiplier (0.5 = -12st, 2.0 = +12st)
    bool grainReverse = false;         // Reverse grain playback
    bool freeze = false;               // Freeze grain position
    bool granularMode = false;         // Enable granular synthesis
    float dryWetMix = 1.0f;            // 0.0 = dry, 1.0 = wet (granular)

    // Master parameters
    float masterGainDb = 0.0f;         // Master gain in dB

    // Grain management
    struct Grain
    {
        double startPosition;      // Position in sample buffer
        double currentPosition;    // Current playback position within grain
        double grainLength;        // Length of grain in samples
        double pitchRatio;         // Pitch ratio for this grain
        float amplitude;           // Current amplitude (envelope)
        bool isActive;             // Is this grain currently playing
        bool isReverse;           // Play grain in reverse
        int samplesRemaining;      // Samples left to play

        Grain() : startPosition(0), currentPosition(0), grainLength(0),
                 pitchRatio(1.0), amplitude(0), isActive(false),
                 isReverse(false), samplesRemaining(0) {}
    };

    static const int maxGrains = 128;  // Maximum concurrent grains
    Grain grains[maxGrains];
    int nextGrainIndex = 0;
    double samplesUntilNextGrain = 0.0;
    double frozenPosition = 0.0;       // Position when freeze was enabled

    // Granular synthesis methods
    float getInterpolatedSample(int channel, double position) const;
    void updateGranularSynthesis(juce::AudioBuffer<float>& buffer);
    void triggerNewGrain();
    void clearAllGrains();
    float calculateGrainEnvelope(float position) const; // position 0-1 within grain
    juce::Random random;

    // ADSR Envelope methods
    void triggerEnvelope();
    void releaseEnvelope();
    float processEnvelope();
    void resetEnvelope();

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BotanicaSynthAudioProcessor)
};
