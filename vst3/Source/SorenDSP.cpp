#include "SorenDSP.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr double pi = 3.14159265358979323846;
}

SorenDSP::SorenDSP (double sr) : sampleRate (sr) {}

std::pair<double, double> SorenDSP::autoPadOutput (double totalInDb)
{
    if (totalInDb >= 20)
        return { -20, std::max (-10.5, std::min (0.0, -(totalInDb - 20))) };
    if (totalInDb >= 10)
        return { -10, std::max (-10.5, std::min (0.0, -(totalInDb - 10))) };
    return { 0, std::max (-10.5, std::min (0.0, -totalInDb)) };
}

void SorenDSP::setSampleRate (double sr)
{
    if (sr > 0 && sr != sampleRate)
    {
        sampleRate = sr;
        resetStates();
    }
}

void SorenDSP::resetStates()
{
    y1L = y1R = y2L = y2R = 0;
    sagL = sagR = 0;
    fluxL = fluxR = 0;
    dcInL = dcOutL = dcInR = dcOutR = 0;
    upsampleStateL = upsampleStateR = 0;
    smoothH2 = smoothH3 = smoothH4 = smoothH5 = smoothH6 = smoothH7 = smoothThd = 0;
    biasL1 = biasL2 = biasR1 = biasR2 = 0;

    meterCount = 0;
    meterPeakInL = meterPeakInR = meterPeakOutL = meterPeakOutR = 0;
    meterMaxDriveL = meterMaxDriveR = 0;
    meterBypassed = false;
}

double SorenDSP::getEffectiveXOverFreq (double freq, double mult, FilterMode mode) const
{
    if (mode == FilterMode::WIDE_MID)
        return freq * 3;
    return freq * mult;
}

void SorenDSP::process (const float* inputL, const float* inputR, float* outputL, float* outputR,
                       int numSamples, const SorenParameters& params)
{
    int done = 0;
    while (done < numSamples)
    {
        const int len = std::min (numSamples - done, meterBlockSize - meterCount);
        processSegment (inputL + done, inputR + done, outputL + done, outputR + done, len, params);
        std::copy (outputL + done, outputL + done + len, meterBlock.begin() + meterCount);
        meterCount += len;
        done += len;

        if (meterCount == meterBlockSize)
        {
            if (meterBypassed)
            {
                smoothH2 *= 0.8;
                smoothH3 *= 0.8;
                smoothThd *= 0.8;
            }

            latestMetrics = computeMetering (meterPeakInL, meterPeakInR, meterPeakOutL, meterPeakOutR,
                                             meterMaxDriveL, meterMaxDriveR,
                                             meterBlock.data(), meterBlockSize, params);
            meterCount = 0;
            meterPeakInL = meterPeakInR = meterPeakOutL = meterPeakOutR = 0;
            meterMaxDriveL = meterMaxDriveR = 0;
        }
    }
}

void SorenDSP::processSegment (const float* inputL, const float* inputR, float* outputL, float* outputR,
                              int len, const SorenParameters& params)
{
    if (params.hardBypass || ! params.power)
    {
        double peakInL = 0;
        double peakInR = 0;
        for (int i = 0; i < len; i++)
        {
            const float inL = inputL[i];
            const float inR = inputR[i];
            outputL[i] = inL;
            outputR[i] = inR;
            peakInL = std::max (peakInL, (double) std::abs (inL));
            peakInR = std::max (peakInR, (double) std::abs (inR));
        }
        meterPeakInL = std::max (meterPeakInL, peakInL);
        meterPeakInR = std::max (meterPeakInR, peakInR);
        meterPeakOutL = std::max (meterPeakOutL, peakInL);
        meterPeakOutR = std::max (meterPeakOutR, peakInR);
        meterBypassed = true;
        return;
    }
    meterBypassed = false;

    const bool isLinked = params.channelLink;

    const double totalInputGainDbL = params.inputGain + params.inputRange;
    const double inputLinearGainL = std::pow (10.0, totalInputGainDbL / 20);
    const double totalInputGainDbR = isLinked ? totalInputGainDbL
                                              : params.inputGainR + params.inputRangeR;
    const double inputLinearGainR = std::pow (10.0, totalInputGainDbR / 20);

    double effectiveOutputAttenDbL = params.outputAtten + params.outputRange;
    if (params.autoPad)
    {
        const auto [range, atten] = autoPadOutput (totalInputGainDbL);
        effectiveOutputAttenDbL = range + atten;
    }
    const double outputLinearGainL = std::pow (10.0, effectiveOutputAttenDbL / 20);

    double effectiveOutputAttenDbR = isLinked ? effectiveOutputAttenDbL
                                              : params.outputAttenR + params.outputRangeR;
    if (params.autoPad)
    {
        const auto [range, atten] = autoPadOutput (totalInputGainDbR);
        effectiveOutputAttenDbR = range + atten;
    }
    const double outputLinearGainR = std::pow (10.0, effectiveOutputAttenDbR / 20);

    const double symFractionL = params.symmetry / 100;
    const double deltaL = (symFractionL - 0.5) * 2.0;
    const double biasShiftL = deltaL * 0.42;
    const double g1L = 1.0 + deltaL * 0.12;
    const double g2L = 1.0 - deltaL * 0.12;

    const double symRVal = isLinked ? params.symmetry : params.symmetryR;
    const double symFractionR = symRVal / 100;
    const double deltaR = (symFractionR - 0.5) * 2.0;
    const double biasShiftR = deltaR * 0.42;
    const double g1R = 1.0 + deltaR * 0.12;
    const double g2R = 1.0 - deltaR * 0.12;

    const double feedback = params.feedback;
    double beta = 0.0;
    double loopComp = 1.0;
    if (feedback == 5)
    {
        beta = 0.35;
        loopComp = 1.0 + beta;
    }
    else if (feedback == 10)
    {
        beta = 0.85;
        loopComp = 1.0 + beta;
    }

    const double dt = 1 / sampleRate;
    const FilterMode modeL = params.filterMode;
    const double fcL = getEffectiveXOverFreq (params.xOverFreq, params.xOverMultiplier, modeL);
    const double rcL = 1 / (2 * pi * fcL);
    const double filterAlphaL = std::min (0.999, dt / (rcL + dt));

    const FilterMode modeR = isLinked ? modeL : params.filterModeR;
    const double fcR = getEffectiveXOverFreq (isLinked ? params.xOverFreq : params.xOverFreqR,
                                              isLinked ? params.xOverMultiplier : params.xOverMultiplierR,
                                              modeR);
    const double rcR = 1 / (2 * pi * fcR);
    const double filterAlphaR = std::min (0.999, dt / (rcR + dt));

    const double wetRatio = params.xFade / 100;
    const double dryRatio = 1 - wetRatio;

    const double sagAttackAlpha = dt / (0.002 + dt);
    const double sagReleaseAlpha = dt / (0.065 + dt);

    const double ironLpAlpha = dt / (1 / (2 * pi * 90) + dt);

    const bool useOversampling = params.oversampling != OversamplingMode::OFF;

    const double sifeTarget = params.transformer == TransformerType::SIFE ? 1.0 : 0.0;
    const double xformFadeStep = 1.0 / std::floor (sampleRate * 0.300);

    const double dcAlpha = std::exp (-2.0 * pi * 5.0 / sampleRate);

    double peakInL = 0;
    double peakInR = 0;
    double peakOutL = 0;
    double peakOutR = 0;
    double maxDriveL = 0;
    double maxDriveR = 0;

    for (int i = 0; i < len; i++)
    {
        double inL = inputL[i];
        double inR = inputR[i];

        peakInL = std::max (peakInL, std::abs (inL));
        peakInR = std::max (peakInR, std::abs (inR));

        if (params.msIn)
        {
            const double mid = (inL + inR) * 0.70710678;
            const double side = (inL - inR) * 0.70710678;
            inL = mid;
            inR = side;
        }

        const double drivenInL = inL * inputLinearGainL;
        const double drivenInR = inR * inputLinearGainR;

        double distInL = drivenInL;
        double cleanL = 0;
        if (modeL == FilterMode::HP || modeL == FilterMode::HP_LP)
        {
            y1L += filterAlphaL * (drivenInL - y1L);
            distInL = drivenInL - y1L;
            cleanL = y1L;
        }
        else if (modeL == FilterMode::LP)
        {
            y1L += filterAlphaL * (drivenInL - y1L);
            distInL = y1L;
            cleanL = drivenInL - y1L;
        }
        else if (modeL == FilterMode::BAND_PASS)
        {
            y1L += filterAlphaL * (drivenInL - y1L);
            const double hpL = drivenInL - y1L;
            const double fc2 = std::min (sampleRate * 0.45, fcL * 2.8);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2L += alpha2 * (hpL - y2L);
            distInL = y2L;
            cleanL = drivenInL - y2L;
        }
        else if (modeL == FilterMode::BAND_REJECT)
        {
            y1L += filterAlphaL * (drivenInL - y1L);
            const double hpL = drivenInL - y1L;
            const double fc2 = std::min (sampleRate * 0.45, fcL * 2.8);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2L += alpha2 * (hpL - y2L);
            distInL = drivenInL - y2L;
            cleanL = y2L;
        }
        else if (modeL == FilterMode::WIDE_MID)
        {
            y1L += (filterAlphaL * 0.6) * (drivenInL - y1L);
            const double hpL = drivenInL - y1L;
            const double fc2 = std::min (sampleRate * 0.45, fcL * 4.2);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2L += alpha2 * (hpL - y2L);
            distInL = y2L;
            cleanL = drivenInL - y2L;
        }

        double distInR = drivenInR;
        double cleanR = 0;
        if (modeR == FilterMode::HP || modeR == FilterMode::HP_LP)
        {
            y1R += filterAlphaR * (drivenInR - y1R);
            distInR = drivenInR - y1R;
            cleanR = y1R;
        }
        else if (modeR == FilterMode::LP)
        {
            y1R += filterAlphaR * (drivenInR - y1R);
            distInR = y1R;
            cleanR = drivenInR - y1R;
        }
        else if (modeR == FilterMode::BAND_PASS)
        {
            y1R += filterAlphaR * (drivenInR - y1R);
            const double hpR = drivenInR - y1R;
            const double fc2 = std::min (sampleRate * 0.45, fcR * 2.8);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2R += alpha2 * (hpR - y2R);
            distInR = y2R;
            cleanR = drivenInR - y2R;
        }
        else if (modeR == FilterMode::BAND_REJECT)
        {
            y1R += filterAlphaR * (drivenInR - y1R);
            const double hpR = drivenInR - y1R;
            const double fc2 = std::min (sampleRate * 0.45, fcR * 2.8);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2R += alpha2 * (hpR - y2R);
            distInR = drivenInR - y2R;
            cleanR = y2R;
        }
        else if (modeR == FilterMode::WIDE_MID)
        {
            y1R += (filterAlphaR * 0.6) * (drivenInR - y1R);
            const double hpR = drivenInR - y1R;
            const double fc2 = std::min (sampleRate * 0.45, fcR * 4.2);
            const double rc2 = 1 / (2 * pi * fc2);
            const double alpha2 = std::min (0.999, dt / (rc2 + dt));
            y2R += alpha2 * (hpR - y2R);
            distInR = y2R;
            cleanR = drivenInR - y2R;
        }

        maxDriveL = std::max (maxDriveL, std::abs (distInL));
        maxDriveR = std::max (maxDriveR, std::abs (distInR));

        const double targetSagL = std::min (0.25, std::abs (distInL) * 0.05);
        const double targetSagR = std::min (0.25, std::abs (distInR) * 0.05);
        sagL += (targetSagL > sagL ? sagAttackAlpha : sagReleaseAlpha) * (targetSagL - sagL);
        sagR += (targetSagR > sagR ? sagAttackAlpha : sagReleaseAlpha) * (targetSagR - sagR);

        double tubeOutL;
        double tubeOutR;

        if (useOversampling)
        {
            const double midInL = 0.5 * (distInL + upsampleStateL);
            const double midInR = 0.5 * (distInR + upsampleStateR);
            upsampleStateL = distInL;
            upsampleStateR = distInR;

            const double s1L = processPushPullStage (midInL, g1L, g2L, biasShiftL, beta, loopComp, sagL);
            const double s1R = processPushPullStage (midInR, g1R, g2R, biasShiftR, beta, loopComp, sagR);

            const double s2L = processPushPullStage (distInL, g1L, g2L, biasShiftL, beta, loopComp, sagL);
            const double s2R = processPushPullStage (distInR, g1R, g2R, biasShiftR, beta, loopComp, sagR);

            tubeOutL = 0.5 * (s1L + s2L);
            tubeOutR = 0.5 * (s1R + s2R);
        }
        else
        {
            tubeOutL = processPushPullStage (distInL, g1L, g2L, biasShiftL, beta, loopComp, sagL);
            tubeOutR = processPushPullStage (distInR, g1R, g2R, biasShiftR, beta, loopComp, sagR);
        }

        if (sifeMix < sifeTarget) sifeMix = std::min (sifeTarget, sifeMix + xformFadeStep);
        else if (sifeMix > sifeTarget) sifeMix = std::max (sifeTarget, sifeMix - xformFadeStep);

        double xformedL = tubeOutL;
        double xformedR = tubeOutR;

        if (sifeMix > 0)
        {
            fluxL += ironLpAlpha * (tubeOutL - fluxL);
            fluxR += ironLpAlpha * (tubeOutR - fluxR);

            const double highL = tubeOutL - fluxL;
            const double highR = tubeOutR - fluxR;

            const double ironDrive = 1.35;
            const double satFluxL = std::tanh (fluxL * ironDrive) / ironDrive;
            const double satFluxR = std::tanh (fluxR * ironDrive) / ironDrive;

            const double sifeL = highL + satFluxL;
            const double sifeR = highR + satFluxR;

            xformedL = sifeMix == 1.0 ? sifeL : (1.0 - sifeMix) * tubeOutL + sifeMix * sifeL;
            xformedR = sifeMix == 1.0 ? sifeR : (1.0 - sifeMix) * tubeOutR + sifeMix * sifeR;
        }

        const double summedL = params.solo ? xformedL : (cleanL + xformedL);
        const double summedR = params.solo ? xformedR : (cleanR + xformedR);

        const double postAttenL = summedL * outputLinearGainL;
        const double postAttenR = summedR * outputLinearGainR;

        double wetL = inL * dryRatio + postAttenL * wetRatio;
        double wetR = inR * dryRatio + postAttenR * wetRatio;

        if (params.dacProtection)
        {
            wetL = softAnalogCeiling (wetL);
            wetR = softAnalogCeiling (wetR);
        }

        double finalL = wetL;
        double finalR = wetR;
        if (params.msOut)
        {
            finalL = (wetL + wetR) * 0.70710678;
            finalR = (wetL - wetR) * 0.70710678;
        }

        if (params.muteL) finalL = 0;
        if (params.muteR) finalR = 0;

        const double newDcOutL = finalL - dcInL + dcAlpha * dcOutL;
        dcInL = finalL;
        dcOutL = std::isnan (newDcOutL) ? 0 : newDcOutL;

        const double newDcOutR = finalR - dcInR + dcAlpha * dcOutR;
        dcInR = finalR;
        dcOutR = std::isnan (newDcOutR) ? 0 : newDcOutR;

        outputL[i] = (float) dcOutL;
        outputR[i] = (float) dcOutR;

        peakOutL = std::max (peakOutL, (double) std::abs (outputL[i]));
        peakOutR = std::max (peakOutR, (double) std::abs (outputR[i]));
    }

    meterPeakInL = std::max (meterPeakInL, peakInL);
    meterPeakInR = std::max (meterPeakInR, peakInR);
    meterPeakOutL = std::max (meterPeakOutL, peakOutL);
    meterPeakOutR = std::max (meterPeakOutR, peakOutR);
    meterMaxDriveL = std::max (meterMaxDriveL, maxDriveL);
    meterMaxDriveR = std::max (meterMaxDriveR, maxDriveR);
}

double SorenDSP::processPushPullStage (double v, double g1, double g2, double biasShift,
                                      double beta, double loopComp, double sag) const
{
    const double effGain1 = g1 * (1.0 - sag * 0.5);
    const double effGain2 = g2 * (1.0 - sag * 0.5);

    const double uIn = v * loopComp;

    double y = uIn / (1.0 + beta);
    for (int iter = 0; iter < 4; iter++)
    {
        const double u = uIn - beta * y;

        const double v1 = u * effGain1 + biasShift;
        const double v2 = -u * effGain2 - biasShift;

        const double q1 = pentodeConduction (biasShift);
        const double q2 = pentodeConduction (-biasShift);

        const double p1 = pentodeConduction (v1) - q1;
        const double p2 = pentodeConduction (v2) - q2;

        y = 0.5 * (p1 - p2);
    }

    return y;
}

double SorenDSP::pentodeConduction (double v)
{
    if (v >= 0)
        return v / std::pow (1.0 + std::pow (v * 0.72, 2.4), 1 / 2.4);

    const double x = -v;
    return -x / std::pow (1.0 + std::pow (x * 0.95, 2.0), 1 / 2.0);
}

double SorenDSP::softAnalogCeiling (double x)
{
    const double threshold = 0.92;
    const double absX = std::abs (x);

    if (absX <= threshold)
        return x;

    const double excess = absX - threshold;
    const double maxHeadroom = 0.065;
    const double compressedExcess = maxHeadroom * std::tanh (excess / maxHeadroom);
    const double sign = x >= 0 ? 1 : -1;
    return sign * (threshold + compressedExcess);
}

SorenMeteringData SorenDSP::computeMetering (double peakInL, double peakInR, double peakOutL, double peakOutR,
                                           double maxDriveL, double maxDriveR,
                                           const float* audioBlock, int audioBlockLength,
                                           const SorenParameters& params)
{
    const double inLdB = peakInL > 1e-5 ? 20 * std::log10 (peakInL) : -80;
    const double inRdB = peakInR > 1e-5 ? 20 * std::log10 (peakInR) : -80;
    const double outLdB = peakOutL > 1e-5 ? 20 * std::log10 (peakOutL) : -80;
    const double outRdB = peakOutR > 1e-5 ? 20 * std::log10 (peakOutR) : -80;

    const double drive = std::max (maxDriveL, maxDriveR);
    const double levelRef18 = drive > 1e-4 ? std::max (-10.0, std::min (20.0, 20 * std::log10 (drive) - 2.0)) : -10;

    double measuredH2 = 0.0;
    double measuredH3 = 0.0;
    double measuredH4 = 0.0;
    double measuredH5 = 0.0;
    double measuredH6 = 0.0;
    double measuredH7 = 0.0;
    double measuredThd = 0.0;

    bool is1kSine = false;
    double fundMag = 0;
    double h2Mag = 0, h3Mag = 0, h4Mag = 0, h5Mag = 0, h6Mag = 0, h7Mag = 0;

    if (audioBlockLength >= 256 && (peakOutL > 1e-4 || peakOutR > 1e-4))
    {
        const int N = audioBlockLength;
        double totalEnergy = 0;
        for (int n = 0; n < N; n++)
        {
            const double s = audioBlock[n];
            totalEnergy += s * s;
        }
        const double meanPower = totalEnergy / N;

        const double f0 = 1000.0;
        const double sr = sampleRate;
        const double twoPiOverSr = (2.0 * pi) / sr;

        double fundRe = 0, fundIm = 0;
        double h2Re = 0, h2Im = 0;
        double h3Re = 0, h3Im = 0;
        double h4Re = 0, h4Im = 0;
        double h5Re = 0, h5Im = 0;
        double h6Re = 0, h6Im = 0;
        double h7Re = 0, h7Im = 0;

        for (int n = 0; n < N; n++)
        {
            const double s = audioBlock[n];
            const double theta1 = f0 * n * twoPiOverSr;
            fundRe += s * std::cos (theta1); fundIm -= s * std::sin (theta1);
            const double theta2 = 2.0 * theta1;
            h2Re += s * std::cos (theta2); h2Im -= s * std::sin (theta2);
            const double theta3 = 3.0 * theta1;
            h3Re += s * std::cos (theta3); h3Im -= s * std::sin (theta3);
            const double theta4 = 4.0 * theta1;
            h4Re += s * std::cos (theta4); h4Im -= s * std::sin (theta4);
            const double theta5 = 5.0 * theta1;
            h5Re += s * std::cos (theta5); h5Im -= s * std::sin (theta5);
            const double theta6 = 6.0 * theta1;
            h6Re += s * std::cos (theta6); h6Im -= s * std::sin (theta6);
            const double theta7 = 7.0 * theta1;
            h7Re += s * std::cos (theta7); h7Im -= s * std::sin (theta7);
        }

        const double fundPower = (fundRe * fundRe + fundIm * fundIm) / (0.5 * N * N);
        if (meanPower > 1e-6 && (fundPower / meanPower) > 0.40)
        {
            is1kSine = true;
            fundMag = std::sqrt (fundRe * fundRe + fundIm * fundIm);
            h2Mag = std::sqrt (h2Re * h2Re + h2Im * h2Im);
            h3Mag = std::sqrt (h3Re * h3Re + h3Im * h3Im);
            h4Mag = std::sqrt (h4Re * h4Re + h4Im * h4Im);
            h5Mag = std::sqrt (h5Re * h5Re + h5Im * h5Im);
            h6Mag = std::sqrt (h6Re * h6Re + h6Im * h6Im);
            h7Mag = std::sqrt (h7Re * h7Re + h7Im * h7Im);
        }
    }

    if (is1kSine && fundMag > 1e-4)
    {
        const bool isSymmetric = params.symmetry == 50;
        measuredH2 = isSymmetric ? 0.000 : (h2Mag / fundMag) * 100.0;
        measuredH3 = (h3Mag / fundMag) * 100.0;
        measuredH4 = isSymmetric ? 0.000 : (h4Mag / fundMag) * 100.0;
        measuredH5 = (h5Mag / fundMag) * 100.0;
        measuredH6 = isSymmetric ? 0.000 : (h6Mag / fundMag) * 100.0;
        measuredH7 = (h7Mag / fundMag) * 100.0;

        const double harmP = measuredH2 * measuredH2 + measuredH3 * measuredH3 + measuredH4 * measuredH4
                           + measuredH5 * measuredH5 + measuredH6 * measuredH6 + measuredH7 * measuredH7;
        measuredThd = std::sqrt (harmP);
    }
    else if (drive > 1e-4 && params.power && ! params.hardBypass)
    {
        const double sym = params.symmetry;
        const double fb = params.feedback;
        const double asymmetry = std::abs (sym - 50) / 50;

        if (asymmetry < 0.005)
        {
            measuredH2 = 0.000;
            measuredH4 = 0.000;
            measuredH6 = 0.000;
        }
        else
        {
            measuredH2 = std::min (15.0, asymmetry * 11.5 * std::pow (10.0, (levelRef18 - 14) / 26));
            measuredH4 = std::min (6.0, measuredH2 * 0.22 * std::pow (10.0, levelRef18 / 30));
            measuredH6 = std::min (3.0, measuredH4 * 0.35);
        }

        if (levelRef18 <= 0)
            measuredH3 = 0.02 * std::pow (10.0, (levelRef18 + 10) / 16);
        else
            measuredH3 = 0.08 * std::pow (10.0, levelRef18 / 11.5);

        if (fb == 5)
            measuredH3 *= 0.65;
        else if (fb == 10)
            measuredH3 *= (levelRef18 < 6) ? 0.35 : 1.35;
        measuredH3 = std::max (0.01, std::min (28.0, measuredH3));

        measuredH5 = std::min (10.0, 0.002 * std::pow (10.0, (levelRef18 + 2) / 8) * (fb == 10 && levelRef18 > 6 ? 1.4 : 1.0));
        measuredH7 = std::min (8.0, 0.001 * std::pow (10.0, (levelRef18 + 4) / 7.5) * (fb == 10 && levelRef18 > 8 ? 1.6 : 1.0));

        const double harmP = measuredH2 * measuredH2 + measuredH3 * measuredH3 + measuredH4 * measuredH4
                           + measuredH5 * measuredH5 + measuredH6 * measuredH6 + measuredH7 * measuredH7;
        measuredThd = std::sqrt (harmP);
    }

    const double ballisticsAlpha = 0.25;
    smoothH2 += ballisticsAlpha * (measuredH2 - smoothH2);
    smoothH3 += ballisticsAlpha * (measuredH3 - smoothH3);
    smoothH4 += ballisticsAlpha * (measuredH4 - smoothH4);
    smoothH5 += ballisticsAlpha * (measuredH5 - smoothH5);
    smoothH6 += ballisticsAlpha * (measuredH6 - smoothH6);
    smoothH7 += ballisticsAlpha * (measuredH7 - smoothH7);
    smoothThd += ballisticsAlpha * (measuredThd - smoothThd);

    auto getTubeLed = [] (double h3Val)
    {
        if (h3Val >= 11.0) return TubeLedStatus::RED;
        if (h3Val >= 2.0) return TubeLedStatus::YELLOW;
        if (h3Val >= 0.2) return TubeLedStatus::GREEN;
        return TubeLedStatus::OFF;
    };

    auto getChannelH3 = [&] (double chDrive)
    {
        if (chDrive < 1e-4) return 0.0;
        if (is1kSine) return smoothH3;
        const double ledShiftDb = 11.5 * std::log10 (0.2 / 0.08) + 2.0;
        const double chLevel = 20 * std::log10 (chDrive) - 2.0 + ledShiftDb;
        double chH3 = chLevel <= 0 ? 0.02 * std::pow (10.0, (chLevel + 10) / 16)
                                   : 0.08 * std::pow (10.0, chLevel / 11.5);
        if (params.feedback == 5) chH3 *= 0.65;
        else if (params.feedback == 10 && chLevel >= 6) chH3 *= 1.35;
        return chH3;
    };

    TubeLedStatus tubeLedL = getTubeLed (getChannelH3 (maxDriveL));
    TubeLedStatus tubeLedR = getTubeLed (getChannelH3 (maxDriveR));

    if (params.muteL || params.hardBypass || ! params.power) tubeLedL = TubeLedStatus::OFF;
    if (params.muteR || params.hardBypass || ! params.power) tubeLedR = TubeLedStatus::OFF;

    const double symL = (params.symmetry - 50) / 50;
    const double symRVal = ((params.channelLink ? params.symmetry : params.symmetryR) - 50) / 50;
    biasL1 = symL * 2.2 + (levelRef18 > 0 ? (levelRef18 / 20) * 0.4 : 0);
    biasL2 = -symL * 2.2 - (levelRef18 > 0 ? (levelRef18 / 20) * 0.3 : 0);
    biasR1 = symRVal * 2.2 + (levelRef18 > 0 ? (levelRef18 / 20) * 0.4 : 0);
    biasR2 = -symRVal * 2.2 - (levelRef18 > 0 ? (levelRef18 / 20) * 0.3 : 0);

    SorenMeteringData m;
    m.inputPeakL = inLdB;
    m.inputPeakR = inRdB;
    m.outputPeakL = outLdB;
    m.outputPeakR = outRdB;
    m.inputLevelRef18Dbu = levelRef18;
    m.thdPercent = std::max (0.0, smoothThd);
    m.h2Percent = std::max (0.0, smoothH2);
    m.h3Percent = std::max (0.0, smoothH3);
    m.h4Percent = std::max (0.0, smoothH4);
    m.h5Percent = std::max (0.0, smoothH5);
    m.h6Percent = std::max (0.0, smoothH6);
    m.h7Percent = std::max (0.0, smoothH7);
    m.tubeLedL = tubeLedL;
    m.tubeLedR = tubeLedR;
    m.biasL1 = biasL1;
    m.biasL2 = biasL2;
    m.biasR1 = biasR1;
    m.biasR2 = biasR2;
    return m;
}
