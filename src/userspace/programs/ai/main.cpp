#include "main.hpp"

#include "drivers/input/Keyboard.hpp"
#include "std/iostream.hpp"
#include "arch/x86_64/syscall/syscall.hpp"
#include "std/noise.hpp"
#include "std/printf.hpp"
#include "drivers/video/openpl/OpenPL.hpp"
#include "kernel/time/Sleep.hpp"
#include "std/string.hpp"

namespace AI {
    using namespace OpenPL;

    Framebuffer framebuffer = {};
    Pipeline pipeline = {};
    Context ctx = {};
    Texture2D texture_image {};
    Texture2D texture_out {};
    MNISTDataset mnist_dataset = {};
    NeuralNetwork net = {};

    static float outputs[] = {
        // X    Y       U     V
        1.0f, -0.1f,  2.0f, 2.0f,
        0.1f, -0.1f,  3.0f, 2.0f,
        0.1f,  0.1f,  3.0f, 3.0f,

        1.0f, -0.1f,  2.0f, 2.0f,
        0.1f,  0.1f,  3.0f, 3.0f,
        1.0f,  0.1f,  2.0f, 3.0f
    };

    static float images[] = {
        // X      Y       U     V
        -0.1f,   0.9f,  1.0f, 0.0f,
        -0.9f,   0.9f,  0.0f, 0.0f,
        -0.9f,  -0.9f,  0.0f, 1.0f,

        -0.1f,   0.9f,  1.0f, 0.0f,
        -0.9f,  -0.9f,  0.0f, 1.0f,
        -0.1f,  -0.9f,  1.0f, 1.0f
    };

    void main(int argc, char **argv) {
        int s_max = 0;
        bool visualize = false;
        if (argc > 1) {
            for (int i = 1; i < argc; i++) {
                if (std::strcmp("-new", argv[i]) == 0) {
                    net.Initialize(784);
                    net.Add_layer(16, ActivationType::ReLU);
                    net.Add_layer(16, ActivationType::ReLU);
                    net.Add_layer(10, ActivationType::Softmax);
                } else if (std::strcmp("-fat", argv[i]) == 0) {
                    mnist_dataset.Close();
                    if (!mnist_dataset.Open("/train-images.idx3-ubyte", "/train-labels.idx1-ubyte")) return;
                } else if (std::strcmp("-ext", argv[i]) == 0) {
                    mnist_dataset.Close();
                    if (!mnist_dataset.Open("/ext2/train-images.idx3-ubyte", "/ext2/train-labels.idx1-ubyte")) return;
                } else if (std::strcmp("-v", argv[i]) == 0) {
                    visualize = true;
                } else if (std::strcmp("-count", argv[i]) == 0) {
                    if (i + 1 < argc) {
                        s_max = std::str_to_int(argv[i+1]);
                    }
                } else if (std::strcmp("-h", argv[i]) == 0) {
                    std::printf("&7Usage: &fai &e[OPTIONS]\n\n");
                    std::printf("&eOption       &fMeaning\n");
                    std::printf("&b-new         &7Create new AI\n");
                    std::printf("&b-fat         &7Use fat32 filesystem\n");
                    std::printf("&b-ext         &7Use ext2 filesystem\n");
                    std::printf("&b-v           &7Visualise\n");
                    std::printf("&b-count COUNT &7Number of samples\n");
                    std::printf("&b-h           &7This text\n");
                    return;
                }
            }
        }

        if (s_max == 0) return;

        const uint64_t start = Time::tick;
        setup_window(80, 60);

        MNISTSample sample{};
        std::vector<float> input;
        input.resize(784);
        uint8_t out[10];

        texture_image.texture = sample.pixels;
        texture_image.width = 28; texture_image.height = 28;
        texture_out.texture = out;
        texture_out.width = 10; texture_out.height = 1;

        ctx.set_vertex_attr_type(0, AttributeType::ATTR_VEC2); // Position
        ctx.set_vertex_attr_type(1, AttributeType::ATTR_VEC2); // UV

        int correct = 0;
        int sample_i = 0;
        while (true) {
            if (sample_i % 10000 == 0) {
                int s = sample_i;
                std::printf("%u%s ", std::Output::std_out, s, std::format_number(s));
                sys_swap_framebuffer();
            }
            const auto key = std::cin();
            const uint64_t stop = Time::tick;
            const uint64_t elapsed = stop - start;
            const uint64_t ms = elapsed * 10;

            if (ms >= 500000) break; // 500s
            if (sample_i >= s_max) break;

            if (key == kb::key_code::KEY_ESC) break;

            if (key == kb::key_code::KEY_SPACE) {
                sys_sleep(1000);
            }


            mnist_dataset.GetSample(sample_i % mnist_dataset.size(), sample);
            for (int i = 0; i < input.size(); i++)
                input[i] = static_cast<float>(sample.pixels[i]) / 255.0f;

            const auto output = net.Train(input, sample.label);
            if (!output) return;
            for (int i = 0; i < output->size(); i++)
                out[i] = static_cast<uint8_t>(output->at(i) * 255.0f);

            sample_i++;
            correct += NeuralNetwork::IsCorrect(*output, sample.label) ? 1 : 0;
            if (!visualize) continue;
            ctx.Clear(NeuralNetwork::IsCorrect(*output, sample.label) ? 0x006600 : 0x660000);

            ctx.bind_vertex_buffer(reinterpret_cast<uint8_t *>(images), 6);
            ctx.Draw(PrimitiveType::TRIANGLES, 0, 6);

            ctx.bind_vertex_buffer(reinterpret_cast<uint8_t *>(outputs), 6);
            ctx.Draw(PrimitiveType::TRIANGLES, 0, 6);

            sys_openPL(&ctx, GL_SWAP);
        }
        const uint64_t stop = Time::tick;
        const uint64_t elapsed = stop - start + 1;
        const uint64_t ms = elapsed * 10;
        if (sample_i == 0) sample_i++;
        //mnist_dataset.Close();
        std::printf("\nTraining &ePLum-AI\n\t&fSamples&7: &a%u\n\t\t&fCorrect&7: &a%u\n\t&f%&7: &b%f&f%\n\t&fTime&7: &a%f%fs\n",
            std::Output::std_out, sample_i, correct, (float)correct / (float)sample_i * 100.0f, (float)ms / 1000.0f);
    }

    void setup_window(const int width, const int height) {
        pipeline.Vertex_shader = vshader;
        pipeline.Fragment_shader = frshader;
        pipeline.near_plane = 0.05f;
        pipeline.far_plane = 1000.0f;
        pipeline.cull_mode = CullingMode::NONE;
        ctx.bind_pipeline(pipeline);

        framebuffer = ctx.create_framebuffer(width, height);
        ctx.bind_framebuffer(framebuffer);
    }
}
