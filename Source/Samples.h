// プラグインに入れてある録音(Assets/samples/*.pack の中の FLAC)を読み込む
#pragma once
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <juce_audio_formats/juce_audio_formats.h>
#include <SampleData.h>

// .pack の形: "SPK1" / 個数(4バイト) / (名前の長さ1バイト, 名前, 大きさ4バイト, FLAC)の繰り返し
inline const std::map<std::string, std::pair<const char*, size_t>>& sampleIndex()
{
    static const auto index = []
    {
        std::map<std::string, std::pair<const char*, size_t>> m;
        for (int i = 0; i < SampleData::namedResourceListSize; ++i)
        {
            int size = 0;
            const char* data = SampleData::getNamedResource (SampleData::namedResourceList[i], size);
            if (data == nullptr || size < 8 || std::memcmp (data, "SPK1", 4) != 0) continue;
            const char* p = data + 8;
            const char* end = data + size;
            for (auto n = juce::ByteOrder::littleEndianInt (data + 4); n > 0 && p < end; --n)
            {
                const auto nameLength = static_cast<size_t> (static_cast<unsigned char> (*p++));
                const std::string name (p, nameLength);
                p += nameLength;
                const auto length = static_cast<size_t> (juce::ByteOrder::littleEndianInt (p));
                p += 4;
                m[name] = { p, length };
                p += length;
            }
        }
        return m;
    }();
    return index;
}

inline bool loadRecordedSample (const char* name, std::vector<float>& l, std::vector<float>& r, double& sourceRate)
{
    const auto found = sampleIndex().find (name);
    if (found == sampleIndex().end()) return false;

    juce::FlacAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader (format.createReaderFor (new juce::MemoryInputStream (found->second.first, found->second.second, false), true));
    if (reader == nullptr) return false;

    const int length = static_cast<int> (reader->lengthInSamples);
    juce::AudioBuffer<float> buffer (static_cast<int> (reader->numChannels), length);
    if (! reader->read (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), 0, length)) return false;

    l.assign (buffer.getReadPointer (0), buffer.getReadPointer (0) + length);
    if (buffer.getNumChannels() > 1) r.assign (buffer.getReadPointer (1), buffer.getReadPointer (1) + length);
    else r.clear();
    sourceRate = reader->sampleRate;
    return true;
}
