// Encodes any audio file miniaudio can decode into Ogg Vorbis
// Usage: kerf_oggenc <input> <output> <quality 0 to 10>

#include <miniaudio.h>
#include <vorbis/vorbisenc.h>

#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr ma_uint64 CHUNK_FRAMES = 4096;

// fixed serial so identical input always produces identical bytes
constexpr int STREAM_SERIAL = 0x6b657266;

void writePage(std::ofstream& out, const ogg_page& page)
{
    out.write(reinterpret_cast<const char*>(page.header), page.header_len);
    out.write(reinterpret_cast<const char*>(page.body), page.body_len);
}

void encode(const std::string& inputPath, const std::filesystem::path& outputPath, float quality)
{
    ma_decoder_config decoderConfig = ma_decoder_config_init(ma_format_f32, 0, 0);
    ma_decoder decoder;
    if (ma_decoder_init_file(inputPath.c_str(), &decoderConfig, &decoder) != MA_SUCCESS)
    {
        throw std::runtime_error("failed to decode " + inputPath);
    }

    ma_format format;
    ma_uint32 channels = 0;
    ma_uint32 sampleRate = 0;
    if (ma_decoder_get_data_format(&decoder, &format, &channels, &sampleRate, nullptr, 0) != MA_SUCCESS)
    {
        ma_decoder_uninit(&decoder);
        throw std::runtime_error("failed to read the format of " + inputPath);
    }

    vorbis_info info;
    vorbis_info_init(&info);
    // libvorbis takes quality as 0 to 1 where oggenc users expect 0 to 10
    if (vorbis_encode_init_vbr(&info, static_cast<long>(channels), static_cast<long>(sampleRate), quality / 10.0f) != 0)
    {
        vorbis_info_clear(&info);
        ma_decoder_uninit(&decoder);
        throw std::runtime_error("libvorbis rejected " + std::to_string(channels) + " channels at "
            + std::to_string(sampleRate) + " Hz for " + inputPath);
    }

    vorbis_comment comment;
    vorbis_comment_init(&comment);
    vorbis_comment_add_tag(&comment, "ENCODER", "kerf_oggenc");

    vorbis_dsp_state dsp;
    vorbis_block block;
    vorbis_analysis_init(&dsp, &info);
    vorbis_block_init(&dsp, &block);

    ogg_stream_state stream;
    ogg_stream_init(&stream, STREAM_SERIAL);

    std::ofstream out(outputPath, std::ios::binary | std::ios::trunc);
    if (!out)
    {
        throw std::runtime_error("failed to open " + outputPath.string());
    }

    // the three header packets get their own pages so audio starts on a fresh page
    ogg_packet identification;
    ogg_packet commentPacket;
    ogg_packet codebooks;
    vorbis_analysis_headerout(&dsp, &comment, &identification, &commentPacket, &codebooks);
    ogg_stream_packetin(&stream, &identification);
    ogg_stream_packetin(&stream, &commentPacket);
    ogg_stream_packetin(&stream, &codebooks);

    ogg_page page;
    while (ogg_stream_flush(&stream, &page) != 0)
    {
        writePage(out, page);
    }

    std::vector<float> interleaved(CHUNK_FRAMES * channels);
    bool endOfStream = false;
    bool inputDone = false;
    while (!endOfStream)
    {
        if (!inputDone)
        {
            ma_uint64 framesRead = 0;
            const ma_result result = ma_decoder_read_pcm_frames(&decoder, interleaved.data(), CHUNK_FRAMES, &framesRead);
            if (result != MA_SUCCESS && result != MA_AT_END)
            {
                throw std::runtime_error("failed while decoding " + inputPath);
            }

            if (framesRead == 0)
            {
                // zero frames tells libvorbis the input has ended
                vorbis_analysis_wrote(&dsp, 0);
                inputDone = true;
            }
            else
            {
                float** buffer = vorbis_analysis_buffer(&dsp, static_cast<int>(framesRead));
                for (ma_uint64 frame = 0; frame < framesRead; ++frame)
                {
                    for (ma_uint32 channel = 0; channel < channels; ++channel)
                    {
                        buffer[channel][frame] = interleaved[frame * channels + channel];
                    }
                }
                vorbis_analysis_wrote(&dsp, static_cast<int>(framesRead));
            }
        }

        while (vorbis_analysis_blockout(&dsp, &block) == 1)
        {
            vorbis_analysis(&block, nullptr);
            vorbis_bitrate_addblock(&block);

            ogg_packet packet;
            while (vorbis_bitrate_flushpacket(&dsp, &packet) == 1)
            {
                ogg_stream_packetin(&stream, &packet);
                while (ogg_stream_pageout(&stream, &page) != 0)
                {
                    writePage(out, page);
                    if (ogg_page_eos(&page) != 0) endOfStream = true;
                }
            }
        }

        // safety net so the loop always ends once the input is drained
        if (inputDone && !endOfStream)
        {
            while (ogg_stream_flush(&stream, &page) != 0)
            {
                writePage(out, page);
            }
            endOfStream = true;
        }
    }

    ogg_stream_clear(&stream);
    vorbis_block_clear(&block);
    vorbis_dsp_clear(&dsp);
    vorbis_comment_clear(&comment);
    vorbis_info_clear(&info);
    ma_decoder_uninit(&decoder);

    out.close();
    if (!out)
    {
        throw std::runtime_error("failed to write " + outputPath.string());
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        std::fprintf(stderr, "Usage: kerf_oggenc <input> <output> <quality 0 to 10>\n");
        return 1;
    }

    const std::string inputPath = argv[1];
    const std::filesystem::path outputPath = argv[2];
    // written beside the output then renamed so a failed encode never looks up to date
    const std::filesystem::path tempPath = outputPath.string() + ".tmp";

    try
    {
        const float quality = std::stof(argv[3]);
        if (quality < 0.0f || quality > 10.0f)
        {
            throw std::runtime_error("quality must be between 0 and 10");
        }

        if (outputPath.has_parent_path())
        {
            std::filesystem::create_directories(outputPath.parent_path());
        }
        encode(inputPath, tempPath, quality);
        std::filesystem::rename(tempPath, outputPath);
    }
    catch (const std::exception& e)
    {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        std::fprintf(stderr, "kerf_oggenc: %s\n", e.what());
        return 1;
    }

    return 0;
}
