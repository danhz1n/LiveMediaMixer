#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <AL/al.h>
#include <AL/alc.h>
#include <GL/glut.h>

#include "wav_loader.hpp"

// Cấu trúc quản lý một "Hạt" hiệu ứng hình ảnh (VFX Particle)
struct Particle {
    float x, y, z;      // Tọa độ vị trí của hạt trong không gian
    float vx, vy, vz;   // Vận tốc di chuyển theo các trục
    float r, g, b;      // Màu sắc (Red, Green, Blue)
    float life;         // Tuổi thọ của hạt (dùng làm độ mờ Alpha giảm dần)
    int type;           // Phân loại hiệu ứng: 1 = Pháo hoa, 2 = Thả Tim, 3 = Khóc
};

// Danh sách động lưu trữ các hạt đang xuất hiện trên màn hình
std::vector<Particle> particles;

// Quản lý các bộ đệm (Buffers) và nguồn phát (Sources) của OpenAL
ALuint bufferBGM, bufferClap, bufferLaugh, bufferCry;
ALuint sourceBGM, sourceClap, sourceLaugh, sourceCry;

// Hàm khởi tạo hệ thống âm thanh OpenAL
void initOpenAL() {
    ALCdevice* device = alcOpenDevice(NULL);
    if (!device) {
        std::cerr << "Lỗi: Không thể kết nối phần cứng âm thanh!" << std::endl;
        return;
    }

    ALCcontext* context = alcCreateContext(device, NULL);
    alcMakeContextCurrent(context);

    std::cout << "OpenAL Engine Active on: " << alcGetString(device, ALC_DEVICE_SPECIFIER) << std::endl;

    // Khởi tạo 4 nguồn phát độc lập cho từng mục đích
    alGenSources(1, &sourceBGM);
    alGenSources(1, &sourceClap);
    alGenSources(1, &sourceLaugh);
    alGenSources(1, &sourceCry);

    // Nạp dữ liệu âm thanh từ các file .wav trong thư mục assets/ vào các bộ đệm tương ứng
    bufferBGM   = loadWav("assets/Funny.wav");
    bufferClap  = loadWav("assets/HandClap.wav");
    bufferLaugh = loadWav("assets/Laugh.wav");
    bufferCry   = loadWav("assets/Cry.wav");

    // Thiết lập riêng cho Nhạc nền (Funny.wav): Tự động phát lặp lại (Looping) và giảm âm lượng
    if (bufferBGM) {
        alSourcei(sourceBGM, AL_BUFFER, bufferBGM);
        alSourcei(sourceBGM, AL_LOOPING, AL_TRUE);
        alSourcef(sourceBGM, AL_GAIN, 0.35f); // Âm lượng 35% để không đè tiếng hiệu ứng
    }
}

// 1. Kích hoạt Hiệu ứng Pháo hoa 🎉 (Bắn các hạt đa sắc từ một tâm ngẫu nhiên)
void triggerFirework() {
    if (bufferClap) {
        alSourcei(sourceClap, AL_BUFFER, bufferClap);
        alSourcePlay(sourceClap); // Phát âm thanh vỗ tay kèm theo
    }

    float centerX = (rand() % 200 - 100) / 100.0f; // Tâm X ngẫu nhiên từ -1.0 đến 1.0
    float centerY = (rand() % 100) / 100.0f;        // Tâm Y ngẫu nhiên từ 0.0 đến 1.0

    for (int i = 0; i < 80; i++) {
        Particle p;
        p.x = centerX;
        p.y = centerY;
        p.z = -2.0f;

        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = (rand() % 100) / 2500.0f + 0.015f;
        p.vx = cos(angle) * speed;
        p.vy = sin(angle) * speed;
        p.vz = 0.0f;

        p.r = (rand() % 100) / 100.0f;
        p.g = (rand() % 100) / 100.0f;
        p.b = (rand() % 100) / 100.0f;
        p.life = 1.0f; // Bắt đầu ở độ mờ tối đa
        p.type = 1;
        particles.push_back(p);
    }
}

// 2. Kích hoạt Hiệu ứng Thả Tim ❤️ (Các khối hình bay từ dưới đáy màn hình lên trên)
void triggerHeart() {
    if (bufferLaugh) {
        alSourcei(sourceLaugh, AL_BUFFER, bufferLaugh);
        alSourcePlay(sourceLaugh); // Phát âm thanh tiếng cười kèm theo
    }

    for (int i = 0; i < 12; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f;
        p.y = -1.5f; // Xuất phát từ rìa dưới màn hình
        p.z = -2.0f;
        p.vx = (rand() % 40 - 20) / 2000.0f;    // Lắc nhẹ trái phải
        p.vy = (rand() % 40) / 2000.0f + 0.02f;  // Vận tốc bay lên hướng trên
        p.vz = 0.0f;

        p.r = 1.0f; p.g = 0.15f; p.b = 0.3f; // Màu hồng đỏ đặc trưng của trái tim
        p.life = 1.0f;
        p.type = 2;
        particles.push_back(p);
    }
}

// 3. Kích hoạt Hiệu ứng Khóc 😭 (Các giọt nước mắt/mưa rơi dọc từ đỉnh màn hình xuống)
void triggerCry() {
    if (bufferCry) {
        alSourcei(sourceCry, AL_BUFFER, bufferCry);
        alSourcePlay(sourceCry); // Phát âm thanh tiếng khóc kèm theo
    }

    for (int i = 0; i < 25; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f;
        p.y = 1.5f; // Xuất phát từ rìa trên màn hình
        p.z = -2.0f;
        p.vx = 0.0f;
        p.vy = -((rand() % 40) / 2000.0f + 0.025f); // Vận tốc rơi xuống dưới
        p.vz = 0.0f;

        p.r = 0.15f; p.g = 0.55f; p.b = 1.0f; // Màu xanh lam của nước mắt
        p.life = 1.0f;
        p.type = 3;
        particles.push_back(p);
    }
}

// Hàm vòng lặp thời gian quản lý logic chuyển động và tuổi thọ của các hạt hạt VFX
void updateEffects(int value) {
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].life -= 0.018f; // Hạt mờ dần theo thời gian

        // Nếu hạt đã mờ hết hoàn toàn, tiến hành xóa khỏi bộ nhớ để tránh rò rỉ RAM
        if (particles[i].life <= 0.0f) {
            particles.erase(particles.begin() + i);
        } else {
            i++; // Di chuyển sang kiểm tra hạt tiếp theo
        }
    }

    glutPostRedisplay(); // Ra lệnh cho OpenGL vẽ lại khung hình mới
    glutTimerFunc(25, updateEffects, 0); // Lặp lại sau mỗi 25 mili-giây (Mượt mà 40 FPS)
}

// Hàm render dựng hình ảnh đồ họa OpenGL
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    // Thiết lập vị trí Camera nhìn trực diện vào không gian sự kiện
    gluLookAt(0.0f, 0.0f, 3.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    // Vẽ Khung nền giả lập không gian hiển thị của Màn hình Livestream
    glColor3f(0.12f, 0.12f, 0.16f);
    glBegin(GL_QUADS);
        glVertex3f(-1.8f, -1.4f, -2.1f);
        glVertex3f(1.8f, -1.4f, -2.1f);
        glVertex3f(1.8f, 1.4f, -2.1f);
        glVertex3f(-1.8f, 1.4f, -2.1f);
    glEnd();

    // Duyệt danh sách và vẽ từng hạt hiệu ứng lên màn hình
    for (const auto& p : particles) {
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glColor4f(p.r, p.g, p.b, p.life); // Áp dụng độ mờ alpha (p.life) giúp hiệu ứng tan biến

        if (p.type == 1) {
            // Vẽ hạt pháo hoa tròn nhỏ
            glutSolidSphere(0.018, 8, 8);
        } 
        else if (p.type == 2) {
            // Vẽ biểu tượng Tim bằng khối nón chóp lộn ngược hình tam giác
            glRotatef(180, 0, 0, 1);
            glutSolidCone(0.04, 0.09, 4, 1);
        } 
        else if (p.type == 3) {
            // Vẽ giọt nước mắt dài rơi bằng khối hộp kéo giãn trục Y
            glScalef(1.0f, 3.2f, 1.0f);
            glutSolidCube(0.012);
        }
        glPopMatrix();
    }

    glutSwapBuffers();
}

// Hàm bắt sự kiện từ bàn phím để kích hoạt tương tác âm thanh & hình ảnh
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case ' ': // Phím Cách (Space): Bật/Tắt nhạc nền Livestream (Funny BGM)
            ALint state;
            alGetSourcei(sourceBGM, AL_SOURCE_STATE, &state);
            if (state == AL_PLAYING) {
                alSourcePause(sourceBGM);
                std::cout << "[Live Stream] Tạm dừng nhạc nền." << std::endl;
            } else {
                alSourcePlay(sourceBGM);
                std::cout << "[Live Stream] Đang phát nhạc nền Funny BGM..." << std::endl;
            }
            break;

        case '1': // Phím 1: Khán giả Vỗ tay + Bắn Pháo Hoa 🎉
            std::cout << "[Live Event] Kích hoạt: VỖ TAY & PHÁO HOA 🎉" << std::endl;
            triggerFirework();
            break;

        case '2': // Phím 2: Khán giả Cười + Thả Tim ❤️
            std::cout << "[Live Event] Kích hoạt: CƯỜI & THẢ TIM ❤️" << std::endl;
            triggerHeart();
            break;

        case '3': // Phím 3: Khán giả Buồn + Thả Khóc 😭
            std::cout << "[Live Event] Kích hoạt: KHÓC & NƯỚC MẮT RƠI 😭" << std::endl;
            triggerCry();
            break;

        case 27: // Phím ESC: Thoát chương trình an toàn
            exit(0);
    }
}

void initOpenGL(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(950, 700);
    glutCreateWindow("TP25219 - Live Studio Media Mixer");

    glEnable(GL_DEPTH_TEST);
    
    // Kích hoạt cơ chế Blend màu để hỗ trợ hiệu ứng hiển thị độ trong suốt (Alpha Channel)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glClearColor(0.04f, 0.04f, 0.05f, 1.0f); // Nền cửa sổ tối xám

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, 950.0 / 700.0, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(25, updateEffects, 0); // Khởi động đồng hồ đếm thời gian
}

int main(int argc, char** argv) {
    initOpenGL(argc, argv);
    initOpenAL();

    std::cout << "\n=================================================================" << std::endl;
    std::cout << "HỆ THỐNG ĐIỀU PHỐI EVENT LIVESTREAM - LIVE MEDIA MIXER ACTIVE" << std::endl;
    std::cout << "-> Nhấn [Phím Space] để BẬT / TẮT luồng nhạc nền Funny BGM có sẵn." << std::endl;
    std::cout << "-> Nhấn [Phím 1] để chèn âm thanh HandClap + Hiệu ứng Pháo hoa 🎉" << std::endl;
    std::cout << "-> Nhấn [Phím 2] để chèn âm thanh Laugh    + Hiệu ứng Thả Tim ❤️" << std::endl;
    std::cout << "-> Nhấn [Phím 3] để chèn âm thanh Cry      + Hiệu ứng Icon Khóc 😭" << std::endl;
    std::cout << "=================================================================" << std::endl;

    glutMainLoop(); // Nhường quyền kiểm soát luồng cho vòng lặp đồ họa vô hạn
    return 0;
}
