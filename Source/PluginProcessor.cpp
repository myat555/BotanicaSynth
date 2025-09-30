/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BotanicaSynthAudioProcessor::BotanicaSynthAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

BotanicaSynthAudioProcessor::~BotanicaSynthAudioProcessor()
{
}

//==============================================================================
const juce::String BotanicaSynthAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BotanicaSynthAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool BotanicaSynthAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool BotanicaSynthAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double BotanicaSynthAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BotanicaSynthAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int BotanicaSynthAudioProcessor::getCurrentProgram()
{
    return 0;
}

void BotanicaSynthAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused(index);
}

const juce::String BotanicaSynthAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused(index);
    return {};
}

void BotanicaSynthAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void BotanicaSynthAudioProcessor::prepareToPlay (double newSampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    sampleRate = newSampleRate;
}

void BotanicaSynthAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BotanicaSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void BotanicaSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    buffer.clear();

    juce::ScopedLock lock(bufferLock);

    // Process MIDI messages
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            // MIDI note-on: Start playback from loop start or beginning
            if (sampleBuffer.getNumSamples() > 0)
            {
                if (loopEnabled)
                {
                    playbackPosition = loopStart * sampleBuffer.getNumSamples();
                    pausedPosition = playbackPosition;
                }
                else
                {
                    playbackPosition = 0.0;
                    pausedPosition = 0.0;
                }
            }
        }
        else if (message.isNoteOff())
        {
            // MIDI note-off: Stop all playback immediately
            playbackPosition = -1.0;
            clearAllGrains(); // Stop granular processing
        }
    }

    // Only process audio if playback is active
    if (sampleBuffer.getNumSamples() > 0 && playbackPosition >= 0.0)
    {
        if (granularMode)
        {
            // Granular synthesis mode with dry/wet mixing
            juce::AudioBuffer<float> dryBuffer(totalNumOutputChannels, buffer.getNumSamples());
            dryBuffer.clear();
            juce::AudioBuffer<float> wetBuffer(totalNumOutputChannels, buffer.getNumSamples());
            wetBuffer.clear();

            // Generate dry signal (normal playback)
            const int numSamplesToProcess = buffer.getNumSamples();
            const int sampleBufferChannels = juce::jmin(sampleBuffer.getNumChannels(), totalNumOutputChannels);
            const double sampleBufferLength = static_cast<double>(sampleBuffer.getNumSamples());
            double loopStartSample = loopEnabled ? loopStart * sampleBufferLength : 0.0;
            double loopEndSample = loopEnabled ? loopEnd * sampleBufferLength : sampleBufferLength;
            double tempPlaybackPos = playbackPosition;

            for (int sample = 0; sample < numSamplesToProcess; ++sample)
            {
                if (tempPlaybackPos >= 0.0 && tempPlaybackPos < sampleBufferLength - 1.0)
                {
                    for (int channel = 0; channel < sampleBufferChannels; ++channel)
                    {
                        auto* dryData = dryBuffer.getWritePointer(channel);
                        dryData[sample] = getInterpolatedSample(channel, tempPlaybackPos);
                    }
                    tempPlaybackPos += 1.0;

                    if (loopEnabled && tempPlaybackPos >= loopEndSample)
                        tempPlaybackPos = loopStartSample;
                }
            }

            // Generate wet signal (granular)
            updateGranularSynthesis(wetBuffer);

            // Mix dry and wet signals
            for (int channel = 0; channel < totalNumOutputChannels; ++channel)
            {
                auto* outputData = buffer.getWritePointer(channel);
                const auto* dryData = dryBuffer.getReadPointer(channel);
                const auto* wetData = wetBuffer.getReadPointer(channel);

                for (int sample = 0; sample < numSamplesToProcess; ++sample)
                {
                    outputData[sample] = dryData[sample] * (1.0f - dryWetMix) + wetData[sample] * dryWetMix;
                }
            }

            // Update actual playback position
            playbackPosition = tempPlaybackPos;
        }
        else
        {
            // Normal sample playback mode
            const int numSamplesToProcess = buffer.getNumSamples();
            const int sampleBufferChannels = juce::jmin(sampleBuffer.getNumChannels(), totalNumOutputChannels);
            const double sampleBufferLength = static_cast<double>(sampleBuffer.getNumSamples());

            // Calculate loop boundaries in samples
            double loopStartSample = loopEnabled ? loopStart * sampleBufferLength : 0.0;
            double loopEndSample = loopEnabled ? loopEnd * sampleBufferLength : sampleBufferLength;

            for (int sample = 0; sample < numSamplesToProcess; ++sample)
            {
                if (playbackPosition >= 0.0 && playbackPosition < sampleBufferLength - 1.0)
                {
                    for (int channel = 0; channel < sampleBufferChannels; ++channel)
                    {
                        auto* outputData = buffer.getWritePointer(channel);
                        outputData[sample] = getInterpolatedSample(channel, playbackPosition);
                    }
                    playbackPosition += 1.0;

                    // Check if we've reached the loop end point
                    if (loopEnabled && playbackPosition >= loopEndSample)
                    {
                        // Loop back to start of loop region
                        playbackPosition = loopStartSample;
                        pausedPosition = loopStartSample;
                    }
                }
                else
                {
                    // Reached end of sample
                    if (loopEnabled)
                    {
                        // Loop back to loop start
                        playbackPosition = loopStartSample;
                        pausedPosition = loopStartSample;
                    }
                    else if (isLooping)
                    {
                        // Standard looping - back to beginning
                        playbackPosition = 0.0;
                        pausedPosition = 0.0;
                    }
                    else
                    {
                        // No looping - stop playback
                        pausedPosition = 0.0;
                        playbackPosition = -1.0;
                        break;
                    }
                }
            }
        }
    }

    // Apply master gain
    float masterGainLinear = juce::Decibels::decibelsToGain(masterGainDb);
    for (int channel = 0; channel < totalNumOutputChannels; ++channel)
    {
        buffer.applyGain(channel, 0, buffer.getNumSamples(), masterGainLinear);
    }
}

//==============================================================================
bool BotanicaSynthAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* BotanicaSynthAudioProcessor::createEditor()
{
    return new BotanicaSynthAudioProcessorEditor (*this);
}

//==============================================================================
void BotanicaSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

void BotanicaSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
void BotanicaSynthAudioProcessor::loadSample(const juce::File& file)
{
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));

    if (reader != nullptr)
    {
        juce::AudioBuffer<float> newBuffer;
        newBuffer.setSize(reader->numChannels, static_cast<int>(reader->lengthInSamples));
        reader->read(&newBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);

        {
            juce::ScopedLock lock(bufferLock);
            sampleBuffer = std::move(newBuffer);
            playbackPosition = -1.0;
            pausedPosition = 0.0; // Reset pause position for new sample
        }
    }
}

void BotanicaSynthAudioProcessor::triggerSample(float position)
{
    juce::ScopedLock lock(bufferLock);
    if (sampleBuffer.getNumSamples() > 0)
    {
        double newPos = static_cast<double>(position) * static_cast<double>(sampleBuffer.getNumSamples());
        newPos = juce::jlimit(0.0, static_cast<double>(sampleBuffer.getNumSamples()) - 1.0, newPos);

        playbackPosition = newPos;
        pausedPosition = newPos; // Also update pause position so it remembers this spot
    }
}

void BotanicaSynthAudioProcessor::stopPlayback()
{
    juce::ScopedLock lock(bufferLock);
    playbackPosition = -1.0;

    // Reset to loop start if loop enabled, otherwise to beginning
    if (loopEnabled && sampleBuffer.getNumSamples() > 0)
        pausedPosition = loopStart * sampleBuffer.getNumSamples();
    else
        pausedPosition = 0.0;

    clearAllGrains(); // Clear any active granular grains
}

void BotanicaSynthAudioProcessor::togglePlayback()
{
    juce::ScopedLock lock(bufferLock);
    if (sampleBuffer.getNumSamples() > 0)
    {
        if (playbackPosition >= 0.0)
        {
            // Currently playing - pause and remember position
            pausedPosition = playbackPosition;
            playbackPosition = -1.0;
            clearAllGrains(); // Clear grains when pausing
        }
        else
        {
            // Currently paused - resume from appropriate position
            if (loopEnabled)
            {
                // When loop is enabled, always start from loop start
                playbackPosition = loopStart * sampleBuffer.getNumSamples();
                pausedPosition = playbackPosition;
            }
            else
            {
                // Resume from paused position
                playbackPosition = pausedPosition;
                // Ensure we don't start beyond the end of the sample
                playbackPosition = juce::jlimit(0.0, static_cast<double>(sampleBuffer.getNumSamples()) - 1.0, playbackPosition);
            }
        }
    }
}

float BotanicaSynthAudioProcessor::getInterpolatedSample(int channel, double position) const
{
    if (sampleBuffer.getNumSamples() == 0 || channel >= sampleBuffer.getNumChannels())
        return 0.0f;

    const auto* channelData = sampleBuffer.getReadPointer(channel);
    const int intPos = static_cast<int>(position);
    const double fraction = position - static_cast<double>(intPos);

    if (intPos >= sampleBuffer.getNumSamples() - 1)
        return channelData[sampleBuffer.getNumSamples() - 1];

    const float sample1 = channelData[intPos];
    const float sample2 = channelData[intPos + 1];

    return static_cast<float>(sample1 + fraction * (sample2 - sample1));
}

// Granular synthesis parameter setters
void BotanicaSynthAudioProcessor::setGrainSize(float sizeMs)
{
    juce::ScopedLock lock(bufferLock);
    grainSizeMs = juce::jlimit(10.0f, 2000.0f, sizeMs);
}

void BotanicaSynthAudioProcessor::setGrainDensity(float density)
{
    juce::ScopedLock lock(bufferLock);
    grainDensity = juce::jlimit(0.1f, 100.0f, density);
}

void BotanicaSynthAudioProcessor::setGrainPosition(float position)
{
    juce::ScopedLock lock(bufferLock);
    grainPosition = juce::jlimit(0.0f, 1.0f, position);
}

void BotanicaSynthAudioProcessor::setGrainSpread(float spread)
{
    juce::ScopedLock lock(bufferLock);
    grainSpread = juce::jlimit(0.0f, 1.0f, spread);
}

void BotanicaSynthAudioProcessor::setGrainPitch(float pitch)
{
    juce::ScopedLock lock(bufferLock);
    grainPitch = juce::jlimit(0.25f, 4.0f, pitch); // +/-24 semitones
}

void BotanicaSynthAudioProcessor::setGrainReverse(bool reverse)
{
    juce::ScopedLock lock(bufferLock);
    grainReverse = reverse;
}

void BotanicaSynthAudioProcessor::setFreeze(bool freezeState)
{
    juce::ScopedLock lock(bufferLock);
    if (freeze != freezeState)
    {
        freeze = freezeState;
        if (freeze)
        {
            // Store current position when freezing
            frozenPosition = grainPosition * sampleBuffer.getNumSamples();
        }
    }
}

void BotanicaSynthAudioProcessor::setGranularMode(bool enabled)
{
    juce::ScopedLock lock(bufferLock);
    granularMode = enabled;
    if (enabled)
    {
        // Initialize granular synthesis
        for (int i = 0; i < maxGrains; ++i)
            grains[i].isActive = false;
        nextGrainIndex = 0;
        samplesUntilNextGrain = 0.0;
    }
}

void BotanicaSynthAudioProcessor::setDryWet(float mix)
{
    juce::ScopedLock lock(bufferLock);
    dryWetMix = juce::jlimit(0.0f, 1.0f, mix);
}

void BotanicaSynthAudioProcessor::setMasterGain(float gainDb)
{
    juce::ScopedLock lock(bufferLock);
    masterGainDb = juce::jlimit(-60.0f, 12.0f, gainDb);
}

// Granular synthesis core methods
void BotanicaSynthAudioProcessor::updateGranularSynthesis(juce::AudioBuffer<float>& buffer)
{
    if (!granularMode || sampleBuffer.getNumSamples() == 0)
        return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin(sampleBuffer.getNumChannels(), buffer.getNumChannels());

    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Check if we need to trigger a new grain
        if (samplesUntilNextGrain <= 0.0)
        {
            triggerNewGrain();
            // Calculate next grain trigger time
            double grainInterval = sampleRate / grainDensity;
            samplesUntilNextGrain = grainInterval;
        }
        samplesUntilNextGrain -= 1.0;

        // Process all active grains
        float outputSample = 0.0f;
        for (int g = 0; g < maxGrains; ++g)
        {
            Grain& grain = grains[g];
            if (!grain.isActive)
                continue;

            // Calculate grain position and envelope
            float grainProgress = static_cast<float>(grain.currentPosition / grain.grainLength);
            float envelope = calculateGrainEnvelope(grainProgress);

            if (envelope > 0.0f && grain.startPosition >= 0 && grain.startPosition < sampleBuffer.getNumSamples())
            {
                double samplePos = grain.startPosition + grain.currentPosition;
                if (grain.isReverse)
                    samplePos = grain.startPosition + grain.grainLength - grain.currentPosition;

                // Ensure we stay within buffer bounds
                samplePos = juce::jlimit(0.0, static_cast<double>(sampleBuffer.getNumSamples() - 1), samplePos);

                float grainSample = getInterpolatedSample(0, samplePos); // Use first channel for grain source
                outputSample += grainSample * envelope * 0.1f; // Scale down to prevent clipping
            }

            // Advance grain position
            grain.currentPosition += grain.pitchRatio;
            grain.samplesRemaining--;

            // Deactivate grain if finished
            if (grain.samplesRemaining <= 0 || grain.currentPosition >= grain.grainLength)
            {
                grain.isActive = false;
            }
        }

        // Write to all output channels
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer(channel);
            channelData[sample] = outputSample;
        }
    }
}

void BotanicaSynthAudioProcessor::triggerNewGrain()
{
    if (sampleBuffer.getNumSamples() == 0)
        return;

    // Find next available grain slot
    Grain& grain = grains[nextGrainIndex];
    nextGrainIndex = (nextGrainIndex + 1) % maxGrains;

    // Calculate grain parameters
    double grainLengthSamples = (grainSizeMs / 1000.0) * sampleRate;
    grain.grainLength = grainLengthSamples;
    grain.currentPosition = 0.0;
    grain.samplesRemaining = static_cast<int>(grainLengthSamples);

    // Calculate grain start position - respect loop region if enabled
    double minPosition, maxPosition, rangeSize;

    if (loopEnabled)
    {
        // Use loop region for grain placement
        minPosition = loopStart * sampleBuffer.getNumSamples();
        maxPosition = loopEnd * sampleBuffer.getNumSamples();
        rangeSize = maxPosition - minPosition;

        double basePosition = freeze ? frozenPosition : (minPosition + grainPosition * rangeSize);
        double spreadAmount = (random.nextFloat() - 0.5f) * 2.0f * grainSpread * rangeSize;
        grain.startPosition = juce::jlimit(minPosition, maxPosition - grainLengthSamples,
                                         basePosition + spreadAmount);
    }
    else
    {
        // Use full sample for grain placement
        double basePosition = freeze ? frozenPosition : grainPosition * sampleBuffer.getNumSamples();
        double spreadAmount = (random.nextFloat() - 0.5f) * 2.0f * grainSpread * sampleBuffer.getNumSamples();
        grain.startPosition = juce::jlimit(0.0, static_cast<double>(sampleBuffer.getNumSamples() - grainLengthSamples),
                                         basePosition + spreadAmount);
    }

    // Set grain properties
    grain.pitchRatio = grainPitch;
    grain.isReverse = grainReverse;
    grain.isActive = true;

    // Add slight pitch randomization per grain for texture
    float pitchRandomization = (random.nextFloat() - 0.5f) * 0.02f; // +/- 1%
    grain.pitchRatio *= (1.0f + pitchRandomization);
}

float BotanicaSynthAudioProcessor::calculateGrainEnvelope(float position) const
{
    // Hanning window for smooth grain envelope
    if (position < 0.0f || position > 1.0f)
        return 0.0f;

    return 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * position));
}

void BotanicaSynthAudioProcessor::clearAllGrains()
{
    // Deactivate all active grains to silence granular processing immediately
    for (int i = 0; i < maxGrains; ++i)
        grains[i].isActive = false;

    samplesUntilNextGrain = 0.0;
}

// Loop region setters
void BotanicaSynthAudioProcessor::setLoopStart(float position)
{
    juce::ScopedLock lock(bufferLock);
    loopStart = juce::jlimit(0.0f, 1.0f, position);
    // Ensure loop start is before loop end
    if (loopStart >= loopEnd)
        loopEnd = juce::jmin(1.0f, loopStart + 0.01f);
}

void BotanicaSynthAudioProcessor::setLoopEnd(float position)
{
    juce::ScopedLock lock(bufferLock);
    loopEnd = juce::jlimit(0.0f, 1.0f, position);
    // Ensure loop end is after loop start
    if (loopEnd <= loopStart)
        loopStart = juce::jmax(0.0f, loopEnd - 0.01f);
}

void BotanicaSynthAudioProcessor::setLoopEnabled(bool enabled)
{
    juce::ScopedLock lock(bufferLock);
    loopEnabled = enabled;
}

// ADSR Envelope setters
void BotanicaSynthAudioProcessor::setAttack(float attackTimeMs)
{
    juce::ScopedLock lock(bufferLock);
    attackMs = juce::jlimit(0.1f, 5000.0f, attackTimeMs);
}

void BotanicaSynthAudioProcessor::setDecay(float decayTimeMs)
{
    juce::ScopedLock lock(bufferLock);
    decayMs = juce::jlimit(0.1f, 5000.0f, decayTimeMs);
}

void BotanicaSynthAudioProcessor::setSustain(float level)
{
    juce::ScopedLock lock(bufferLock);
    sustainLevel = juce::jlimit(0.0f, 1.0f, level);
}

void BotanicaSynthAudioProcessor::setRelease(float releaseTimeMs)
{
    juce::ScopedLock lock(bufferLock);
    releaseMs = juce::jlimit(0.1f, 5000.0f, releaseTimeMs);
}

void BotanicaSynthAudioProcessor::setADSREnabled(bool enabled)
{
    juce::ScopedLock lock(bufferLock);
    adsrEnabled = enabled;
    if (!enabled)
        resetEnvelope();
}

// ADSR Envelope methods
void BotanicaSynthAudioProcessor::triggerEnvelope()
{
    envelopePhase = EnvelopePhase::Attack;
    envelopeSampleCounter = 0.0;
}

void BotanicaSynthAudioProcessor::releaseEnvelope()
{
    if (envelopePhase != EnvelopePhase::Idle)
    {
        envelopePhase = EnvelopePhase::Release;
        envelopeSampleCounter = 0.0;
    }
}

void BotanicaSynthAudioProcessor::resetEnvelope()
{
    envelopePhase = EnvelopePhase::Idle;
    envelopeLevel = 0.0;
    envelopeSampleCounter = 0.0;
}

float BotanicaSynthAudioProcessor::processEnvelope()
{
    if (!adsrEnabled || envelopePhase == EnvelopePhase::Idle)
        return 1.0f;

    double attackSamples = (attackMs / 1000.0) * sampleRate;
    double decaySamples = (decayMs / 1000.0) * sampleRate;
    double releaseSamples = (releaseMs / 1000.0) * sampleRate;

    switch (envelopePhase)
    {
        case EnvelopePhase::Attack:
            if (attackSamples > 0.0)
            {
                envelopeLevel = envelopeSampleCounter / attackSamples;
                envelopeSampleCounter += 1.0;

                if (envelopeLevel >= 1.0)
                {
                    envelopeLevel = 1.0;
                    envelopePhase = EnvelopePhase::Decay;
                    envelopeSampleCounter = 0.0;
                }
            }
            else
            {
                envelopeLevel = 1.0;
                envelopePhase = EnvelopePhase::Decay;
            }
            break;

        case EnvelopePhase::Decay:
            if (decaySamples > 0.0)
            {
                double decayProgress = envelopeSampleCounter / decaySamples;
                envelopeLevel = 1.0 - (decayProgress * (1.0 - sustainLevel));
                envelopeSampleCounter += 1.0;

                if (envelopeLevel <= sustainLevel || envelopeSampleCounter >= decaySamples)
                {
                    envelopeLevel = sustainLevel;
                    envelopePhase = EnvelopePhase::Sustain;
                    envelopeSampleCounter = 0.0;
                }
            }
            else
            {
                envelopeLevel = sustainLevel;
                envelopePhase = EnvelopePhase::Sustain;
            }
            break;

        case EnvelopePhase::Sustain:
            envelopeLevel = sustainLevel;
            break;

        case EnvelopePhase::Release:
            if (releaseSamples > 0.0)
            {
                double releaseStartLevel = envelopeLevel;
                double releaseProgress = envelopeSampleCounter / releaseSamples;
                envelopeLevel = releaseStartLevel * (1.0 - releaseProgress);
                envelopeSampleCounter += 1.0;

                if (envelopeLevel <= 0.0 || envelopeSampleCounter >= releaseSamples)
                {
                    envelopeLevel = 0.0;
                    envelopePhase = EnvelopePhase::Idle;
                }
            }
            else
            {
                envelopeLevel = 0.0;
                envelopePhase = EnvelopePhase::Idle;
            }
            break;

        case EnvelopePhase::Idle:
        default:
            envelopeLevel = 0.0;
            break;
    }

    return static_cast<float>(envelopeLevel);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BotanicaSynthAudioProcessor();
}
