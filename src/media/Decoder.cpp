#include "media/Snapshot.h"
#include <cmath>
#include <stdexcept>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
}

namespace lattice {
namespace {
void require(bool ok, const char* message = "Damaged or unsupported audio") {
    if (!ok)
        throw std::runtime_error(message);
}
struct Decoder {
    AVFormatContext* format = avformat_alloc_context();
    AVCodecContext* codec{};
    AVIOContext* io{};
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    SwrContext* convert{};
    Sample audio;
    int channels{}, rate{};
    int64_t total{};
    ~Decoder() {
        swr_free(&convert);
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&codec);
        avformat_close_input(&format);
        if (io)
            av_freep(&io->buffer);
        avio_context_free(&io);
    }
    int open(FileSnapshot& file) {
        require(format && frame && packet);
        auto* buffer = static_cast<uint8_t*>(av_malloc(32768));
        require(buffer);
        io = avio_alloc_context(buffer, 32768, 0, &file, file.read, nullptr, file.seek);
        if (!io)
            av_free(buffer);
        require(io);
        format->pb = io;
        format->flags |= AVFMT_FLAG_CUSTOM_IO;
        format->io_open = [](AVFormatContext*, AVIOContext**, const char*, int, AVDictionary**) {
            return AVERROR(EACCES);
        };
        format->error_recognition = AV_EF_EXPLODE | AV_EF_CRCCHECK;
        require(avformat_open_input(&format, nullptr, nullptr, nullptr) >= 0);
        require(avformat_find_stream_info(format, nullptr) >= 0);
        int stream = -1;
        for (unsigned i = 0; i < format->nb_streams; ++i) {
            auto s = format->streams[i];
            if (s->disposition & AV_DISPOSITION_ATTACHED_PIC)
                continue;
            require(s->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && stream < 0,
                    "Choose one audio stream");
            require(!av_packet_side_data_get(s->codecpar->coded_side_data,
                                             s->codecpar->nb_coded_side_data,
                                             AV_PKT_DATA_ENCRYPTION_INIT_INFO),
                    "Protected audio");
            stream = i;
        }
        require(stream >= 0);
        auto par = format->streams[stream]->codecpar;
        std::string_view container = format->iformat->name;
        auto id = par->codec_id;
        bool pcm = id == AV_CODEC_ID_PCM_U8 || id == AV_CODEC_ID_PCM_S16LE ||
                   id == AV_CODEC_ID_PCM_S24LE || id == AV_CODEC_ID_PCM_S32LE ||
                   id == AV_CODEC_ID_PCM_F32LE || id == AV_CODEC_ID_PCM_F64LE;
        require((container == "wav" && pcm) || (container == "flac" && id == AV_CODEC_ID_FLAC) ||
                (container == "mp3" && id == AV_CODEC_ID_MP3) ||
                ((container == "aac" || container.starts_with("mov,")) && id == AV_CODEC_ID_AAC));
        auto decoder = avcodec_find_decoder(id);
        require(decoder);
        codec = avcodec_alloc_context3(decoder);
        require(codec && avcodec_parameters_to_context(codec, par) >= 0);
        codec->pkt_timebase = format->streams[stream]->time_base;
        codec->err_recognition = AV_EF_EXPLODE | AV_EF_CRCCHECK | AV_EF_BITSTREAM | AV_EF_BUFFER;
        codec->thread_count = 1;
        require(avcodec_open2(codec, decoder, nullptr) >= 0);
        channels = codec->ch_layout.nb_channels;
        rate = codec->sample_rate;
        require((channels == 1 || channels == 2) && rate > 0, "Choose mono or stereo audio");
        audio.rate = std::min(rate, 96000);
        return stream;
    }
    int append(const uint8_t** input, int count) {
        int capacity = swr_get_out_samples(convert, count);
        require(capacity >= 0 && capacity <= 30 * audio.rate + 8192);
        auto old = audio.left.size();
        audio.left.resize(old + capacity);
        if (channels == 2)
            audio.right.resize(old + capacity);
        uint8_t* out[] = {reinterpret_cast<uint8_t*>(audio.left.data() + old),
                          channels == 2 ? reinterpret_cast<uint8_t*>(audio.right.data() + old)
                                        : nullptr};
        int n = swr_convert(convert, out, capacity, input, count);
        require(n >= 0);
        audio.left.resize(old + n);
        if (channels == 2)
            audio.right.resize(old + n);
        return n;
    }
    void feed(AVPacket* pkt) {
        require(avcodec_send_packet(codec, pkt) >= 0);
        for (;;) {
            int status = avcodec_receive_frame(codec, frame);
            if (status == AVERROR_EOF || (status == AVERROR(EAGAIN) && pkt))
                break;
            require(status >= 0 && !frame->decode_error_flags &&
                    !(frame->flags & AV_FRAME_FLAG_CORRUPT));
            require(frame->sample_rate == rate && frame->ch_layout.nb_channels == channels &&
                    frame->format == codec->sample_fmt && frame->nb_samples > 0);
            // libavcodec applies packet skip samples and end padding by default.
            total += frame->nb_samples;
            require(total <= 30LL * rate, "Audio exceeds 30 seconds");
            if (!convert) {
                require(swr_alloc_set_opts2(&convert, &frame->ch_layout, AV_SAMPLE_FMT_FLTP, audio.rate,
                                            &frame->ch_layout, codec->sample_fmt, rate, 0,
                                            nullptr) >= 0);
                require(swr_init(convert) >= 0);
            }
            append(const_cast<const uint8_t**>(frame->extended_data), frame->nb_samples);
            av_frame_unref(frame);
        }
    }
    Sample run(FileSnapshot& file) {
        int stream = open(file);
        int status;
        while ((status = av_read_frame(format, packet)) >= 0) {
            if (packet->stream_index == stream) {
                require(!(packet->flags & AV_PKT_FLAG_CORRUPT) &&
                        !av_packet_get_side_data(packet, AV_PKT_DATA_ENCRYPTION_INFO, nullptr));
                feed(packet);
            }
            av_packet_unref(packet);
        }
        require(status == AVERROR_EOF && !io->error);
        feed(nullptr);
        require(convert && total > 0);
        while (append(nullptr, 0) > 0) {
        }
        auto finite = [](float x) { return std::isfinite(x); };
        require(!audio.left.empty() && std::ranges::all_of(audio.left, finite) &&
                std::ranges::all_of(audio.right, finite));
        return std::move(audio);
    }
};
} // namespace
Loaded decode(const std::filesystem::path& path) {
    Loaded result;
    try {
        FileSnapshot file(path);
        result.ref = file.ref;
        result.sample = std::make_unique<Sample>(Decoder{}.run(file));
    } catch (const std::exception& e) {
        result.error = e.what();
    }
    return result;
}
} // namespace lattice
