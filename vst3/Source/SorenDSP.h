#pragma once

#include "SorenTypes.h"
#include <array>
#include <memory>
#include <utility>
#include <vector>
#include <juce_dsp/juce_dsp.h>

class SorenDSP
{
public:
    static constexpr int meterBlockSize = 2048;

    explicit SorenDSP (double sampleRate = 44100);

    void setSampleRate (double sr);
    double getSampleRate() const { return sampleRate; }
    int getLatencySamples() const { return latency; }
    void resetStates();

    static std::pair<double, double> autoPadOutput (double totalInDb);

    double getEffectiveXOverFreq (double freq, double mult, FilterMode mode) const;

    void process (const float* inputL, const float* inputR, float* outputL, float* outputR,
                  int numSamples, const SorenParameters& params);

    const SorenMeteringData& getLatestMetrics() const { return latestMetrics; }

private:
    void processSegment (const float* inputL, const float* inputR, float* outputL, float* outputR,
                         int len, const SorenParameters& params);
    double processPushPullStage (double v, double g1, double g2, double biasShift,
                                 double beta, double loopComp, double sag) const;
    static double pentodeConduction (double v);
    static double softAnalogCeiling (double x);
    SorenMeteringData computeMetering (double peakInL, double peakInR, double peakOutL, double peakOutR,
                                      double maxDriveL, double maxDriveR,
                                      const float* audioBlock, int audioBlockLength,
                                      const SorenParameters& params);

    double sampleRate = 44100;

    double y1L = 0, y1R = 0, y2L = 0, y2R = 0;

    double sagL = 0, sagR = 0;

    struct IronCore
    {
        double flux = 0, hysteresisField = 0, field = 0;
        double fluxAtTurn = 0, hysteresisFieldAtTurn = 0;
        int direction = 1;
        double process (double source, double driveCorner, double dcFlux, double dt);
        static double saturationField (double fluxInReferenceUnits);
    };
    IronCore coreL, coreR;

    double dcInL = 0, dcOutL = 0, dcInR = 0, dcOutR = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    int latency = 0;
    juce::AudioBuffer<float> oversampleBuffer;
    std::array<double, meterBlockSize> tubeBlockL {}, tubeBlockR {}, cleanBlockL {}, cleanBlockR {},
                                       dryBlockL {}, dryBlockR {}, sagBlockL {}, sagBlockR {};

    struct SampleDelay
    {
        std::vector<double> buffer;
        size_t pos = 0;
        void setLength (int n) { buffer.assign ((size_t) n, 0.0); pos = 0; }
        void clear() { std::fill (buffer.begin(), buffer.end(), 0.0); }
        double process (double x)
        {
            if (buffer.empty()) return x;
            const double y = buffer[pos];
            buffer[pos] = x;
            pos = (pos + 1) % buffer.size();
            return y;
        }
    };
    SampleDelay tubeDelayL, tubeDelayR, cleanDelayL, cleanDelayR, dryDelayL, dryDelayR, bypassDelayL, bypassDelayR;

    double smoothH2 = 0, smoothH3 = 0, smoothH4 = 0, smoothH5 = 0, smoothH6 = 0, smoothH7 = 0, smoothThd = 0;

    double biasL1 = 0, biasL2 = 0, biasR1 = 0, biasR2 = 0;

    double sifeMix = 1.0;

    std::array<float, meterBlockSize> meterBlock {};
    int meterCount = 0;
    double meterPeakInL = 0, meterPeakInR = 0, meterPeakOutL = 0, meterPeakOutR = 0;
    double meterMaxDriveL = 0, meterMaxDriveR = 0;
    bool meterBypassed = false;
    SorenMeteringData latestMetrics;
};
