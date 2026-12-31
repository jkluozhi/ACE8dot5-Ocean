#pragma once

enum class EFlightRadioLine : unsigned char
{
    Silent, Contacts, BossInbound, Showdown
};

// One channel per local pilot. Latch brief contacts during another transmission.
struct FFlightRadio
{
    static constexpr float Duration = 3.2f;
    static constexpr float Gap = .4f;
    EFlightRadioLine Line = EFlightRadioLine::Silent;
    float Remaining = 0.f;
    float Quiet = .55f;
    bool bReportedContacts = false;
    bool bReportedBoss = false;
    bool bReportedShowdown = false;
    bool bInboundPending = false;

    // True only on key-down, so the audio cue cannot restart every tick.
    bool Advance(float Dt, int Contacts, bool BossAlive, bool InRange, bool PhaseTwo)
    {
        using LineType = EFlightRadioLine;
        bInboundPending = BossAlive && !bReportedBoss && (bInboundPending || InRange);
        if (Line != LineType::Silent)
        {
            Remaining -= Dt;
            if (Remaining > 0.f) return false;
            Line = LineType::Silent;
            Quiet = Gap;
            return false;
        }
        Quiet -= Dt;
        if (Quiet > 0.f) return false;
        Quiet = 0.f;
        if (BossAlive && PhaseTwo && !bReportedShowdown)
        {
            Line = LineType::Showdown;
            bReportedShowdown = bReportedBoss = bReportedContacts = true;
        }
        else if (Contacts >= 2 && !bReportedContacts)
        {
            Line = LineType::Contacts;
            bReportedContacts = true;
        }
        else if (bInboundPending)
        {
            Line = LineType::BossInbound;
            bReportedBoss = true;
        }
        else return false;
        Remaining = Duration;
        return true;
    }
};
