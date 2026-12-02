#pragma once

enum class FilterMode { FLAT, HP, LP, HP_LP, BAND_PASS, BAND_REJECT, WIDE_MID };
enum class TransformerType { NANO, SIFE };
enum class OversamplingMode { OFF, X2 };
enum class TubeLedStatus { OFF, GREEN, YELLOW, RED };

struct SorenParameters
{
    bool channelLink = true;

    double xOverFreq = 150;
    double xOverMultiplier = 1;
    FilterMode filterMode = FilterMode::FLAT;

    double inputGain = 0;
    double inputRange = 0;
    double symmetry = 50;
    double feedback = 0;

    TransformerType transformer = TransformerType::SIFE;

    double outputAtten = 0;
    double outputRange = 0;
    bool autoPad = true;
    double xFade = 100;
    bool dacProtection = false;
    OversamplingMode oversampling = OversamplingMode::X2;

    double xOverFreqR = 150;
    double xOverMultiplierR = 1;
    FilterMode filterModeR = FilterMode::FLAT;
    double inputGainR = 0;
    double inputRangeR = 0;
    double outputAttenR = 0;
    double outputRangeR = 0;
    double symmetryR = 50;

    bool msIn = false;
    bool msOut = false;
    bool solo = false;
    bool muteL = false;
    bool muteR = false;
    bool hardBypass = false;
    bool power = true;
};

struct SorenMeteringData
{
    double inputPeakL = -60;
    double inputPeakR = -60;
    double outputPeakL = -60;
    double outputPeakR = -60;
    double inputLevelRef18Dbu = -10;

    double thdPercent = 0;
    double h2Percent = 0;
    double h3Percent = 0;
    double h4Percent = 0;
    double h5Percent = 0;
    double h6Percent = 0;
    double h7Percent = 0;

    TubeLedStatus tubeLedL = TubeLedStatus::OFF;
    TubeLedStatus tubeLedR = TubeLedStatus::OFF;

    double biasL1 = 0;
    double biasL2 = 0;
    double biasR1 = 0;
    double biasR2 = 0;
};
