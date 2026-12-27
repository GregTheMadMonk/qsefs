module qsefs.cvt;

import dxx.errors;
import dxx.overload;

using namespace dxx::errors::literals;

namespace qsefs::cvt {

/**
 * @brief Write track metadata section of the WAV file
 */
static std::vector<char> write_metadata(const Metadata& meta) {
    std::vector<char> ret{};

    template for (constexpr auto& fld : Metadata::all_tags()) {
        static constexpr auto anns = std::define_static_array(
            stdm::annotations_of_with_type(fld, ^^WavTag)
        );

        template for (constexpr auto ann : anns) {
            const auto tag = stdm::extract<WavTag>(ann);

            const auto& field = meta.[:fld:];
            using FieldType = std::remove_cvref_t<decltype(field)>;

            decltype(auto) str = [&meta] -> decltype(auto) {
                if constexpr (std::same_as<FieldType, std::string>) {
                    return meta.[:fld:];
                } else {
                    return std::to_string(meta.[:fld:]);
                }
            } ();

            if (str.empty()) {
                continue;
            }

            for (char c : tag.tag) {
                ret.push_back(c);
            }

            const auto sz = std::bit_cast<std::array<char, 4>>(
                static_cast<u32>(str.size())
            );
            for (char c : sz) {
                ret.push_back(c);
            }

            for (char c : str) {
                ret.push_back(c);
            }

            if (ret.size() % 2 == 1) {
                // Padding to even bytes
                ret.emplace_back();
            }
        }
    }

    return ret;
} // <-- std::vector<char> write_metadata(writer)

std::vector<u8> WAVHeader::pack(u32 data_size, const Metadata& meta) const {
    if (this->bits_per_sample % 8 != 0) {
        throw "Bits per sample that's not divisible by 8 is unsupported: {}"_err
              (this->bits_per_sample);
    }

    return wav::Riff{
        .info_list = {
            .metadata = write_metadata(meta),
        },
        .info_id3 = {
            .metadata = {
                // Stub values for lufs not to trip over files
                { "REPLAYGAIN_TRACK_GAIN",     "-0.00 dB"    },
                { "REPLAYGAIN_TRACK_PEAK",     "1.000000"    },
                { "REPLAYGAIN_TRACK_LOUDNESS", "-18.00 LUFS" },
            },
        },
        .fmt = {
            .tag             = std::to_underlying(this->tag),
            .channels        = this->channels,
            .sample_rate     = this->sample_rate,
            .byte_rate       = this->sample_rate
                               * (this->bits_per_sample / 8)
                               * this->channels,
            .alignment       = static_cast<u16>(
                this->channels * this->bits_per_sample / 8
            ),
            .bits_per_sample = this->bits_per_sample,
        },
        .data = {
            .data_size = data_size,
        },
    }.pack();
} // <-- vector<u8> WAVHeader::pack(data_size, meta) const

u32 WAVHeader::data_size_for(const Duration& dur) const {
    const auto samples = dur.count() * this->sample_rate
                       * Duration::period::num / Duration::period::den;

    return samples * this->bits_per_sample * this->channels / 8;
} // <-- u32 WAVHeader::data_size_for(dur) const

} // <-- namespace qsefs::cvt
