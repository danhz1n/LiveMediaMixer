#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <AL/al.h>
#include <AL/alc.h>
#include <GL/glut.h>
#include <opencv2/opencv.hpp> // Thư viện OpenCV

#include "wav_loader.hpp"

// Cấu trúc quản lý một "Hạt" hiệu ứng hình ảnh (VFX Particle)
struct Particle {
    float x, y, z;
    float vx, vy, vz;
    float r, g, b;
    float life;
    int type; // 1 = Pháo hoa, 2 = Thả Tim, 3 = Khóc, 4 = Wow (Vòng sáng)
};

std::vector<Particle> particles;

// Quản lý OpenAL (Âm thanh)
ALuint bufferBGM, bufferClap, bufferLaugh, bufferCry, bufferWow;
ALuint sourceBGM, sourceClap, sourceLaugh, sourceCry, sourceWow;

// Quản lý OpenCV và Camera Texture (Hình ảnh)
cv::VideoCapture cap;
GLuint cameraTexture;

void initOpenAL() {
    ALCdevice* device = alcOpenDevice(NULL);
    if (!device) {
        std::cerr << "Lỗi: Không thể kết nối phần cứng âm thanh!" << std::endl;
        return;
    }

    ALCcontext* context = alcCreateContext(device, NULL);
    alcMakeContextCurrent(context);

    alGenSources(1, &sourceBGM);
    alGenSources(1, &sourceClap);
    alGenSources(1, &sourceLaugh);
    alGenSources(1, &sourceCry);
    alGenSources(1, &sourceWow); // Nguồn phát cho hiệu ứng Wow

    bufferBGM   = loadWav("assets/Funny.wav");
    bufferClap  = loadWav("assets/HandClap.wav");
    bufferLaugh = loadWav("assets/Laugh.wav");
    bufferCry   = loadWav("assets/Cry.wav");
    bufferWow   = loadWav("assets/wow_final.wav"); // Tải file âm thanh mới

    if (bufferBGM) {
        alSourcei(sourceBGM, AL_BUFFER, bufferBGM);
        alSourcei(sourceBGM, AL_LOOPING, AL_TRUE); // Lặp lại nhạc nền
        alSourcef(sourceBGM, AL_GAIN, 0.75f);      // Âm lượng 50%
    }
}

void initCamera() {
    // Ưu tiên thử mở video0 trước, nếu không được thì tự động thử video1
    cap.open(0, cv::CAP_V4L2); 
    if (!cap.isOpened()) {
        std::cout << "[CẢNH BÁO] Không đọc được /dev/video0, tự động chuyển sang /dev/video1..." << std::endl;
        cap.open(1, cv::CAP_V4L2);
    }

    if (!cap.isOpened()) {
        std::cerr << "[LỖI] Không thể kết nối với bất kỳ Webcam nào!" << std::endl;
    } else {
        std::cout << "[OK] Webcam đã sẵn sàng." << std::endl;
    }

    glGenTextures(1, &cameraTexture);
    glBindTexture(GL_TEXTURE_2D, cameraTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

// ---------------------------------------------------------
// HÀM DỌN DẸP: Dừng toàn bộ âm thanh và xóa các hạt cũ
// ---------------------------------------------------------
void stopAllEffects() {
    particles.clear(); // Xóa sạch hiệu ứng hình ảnh hiện tại
    
    // Dừng ngay lập tức các âm thanh (Giữ nguyên nhạc nền BGM)
    alSourceStop(sourceClap);
    alSourceStop(sourceLaugh);
    alSourceStop(sourceCry);
    alSourceStop(sourceWow);
}

void triggerFirework() {
    stopAllEffects(); // Ngắt hiệu ứng cũ

    if (bufferClap) {
        alSourcei(sourceClap, AL_BUFFER, bufferClap);
        alSourcePlay(sourceClap);
    }
    float centerX = (rand() % 200 - 100) / 100.0f;
    float centerY = (rand() % 100) / 100.0f;

    for (int i = 0; i < 80; i++) {
        Particle p;
        p.x = centerX; p.y = centerY; p.z = -2.0f;
        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = (rand() % 100) / 2500.0f + 0.015f;
        p.vx = cos(angle) * speed; p.vy = sin(angle) * speed; p.vz = 0.0f;
        p.r = (rand() % 100) / 100.0f; p.g = (rand() % 100) / 100.0f; p.b = (rand() % 100) / 100.0f;
        p.life = 1.0f; p.type = 1;
        particles.push_back(p);
    }
}

void triggerHeart() {
    stopAllEffects(); // Ngắt hiệu ứng cũ

    if (bufferLaugh) {
        alSourcei(sourceLaugh, AL_BUFFER, bufferLaugh);
        alSourcePlay(sourceLaugh);
    }
    for (int i = 0; i < 12; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = -1.5f; p.z = -2.0f;
        p.vx = (rand() % 40 - 20) / 2000.0f; p.vy = (rand() % 40) / 2000.0f + 0.02f; p.vz = 0.0f;
        p.r = 1.0f; p.g = 0.15f; p.b = 0.3f;
        p.life = 1.0f; p.type = 2;
        particles.push_back(p);
    }
}

void triggerCry() {
    stopAllEffects(); // Ngắt hiệu ứng cũ

    if (bufferCry) {
        alSourcei(sourceCry, AL_BUFFER, bufferCry);
        alSourcePlay(sourceCry);
    }
    for (int i = 0; i < 25; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = 1.5f; p.z = -2.0f;
        p.vx = 0.0f; p.vy = -((rand() % 40) / 2000.0f + 0.025f); p.vz = 0.0f;
        p.r = 0.15f; p.g = 0.55f; p.b = 1.0f;
        p.life = 1.0f; p.type = 3;
        particles.push_back(p);
    }
}

void triggerWow() {
    stopAllEffects(); // Ngắt hiệu ứng cũ

    if (bufferWow) {
        alSourcei(sourceWow, AL_BUFFER, bufferWow);
        alSourcePlay(sourceWow);
    }
    
    // Tạo 15 vòng sáng bay lơ lửng ngẫu nhiên
    for (int i = 0; i < 15; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; 
        p.y = (rand() % 200 - 100) / 100.0f; 
        p.z = -2.0f;
        p.vx = (rand() % 20 - 10) / 2000.0f; 
        p.vy = (rand() % 20 - 10) / 2000.0f; 
        p.vz = 0.0f;
        
        p.r = 1.0f; p.g = 0.8f; p.b = 0.0f; // Màu Vàng (Gold)
        p.life = 1.0f; 
        p.type = 4; // Loại hiệu ứng mới
        particles.push_back(p);
    }
}

void updateEffects(int value) {
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].life -= 0.018f;

        if (particles[i].life <= 0.0f) {
            particles.erase(particles.begin() + i);
        } else {
            i++;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(25, updateEffects, 0);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    gluLookAt(0.0f, 0.0f, 3.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    // ==========================================
    // Render Livestream Camera bằng OpenCV
    // ==========================================
    cv::Mat frame;
    if (cap.isOpened()) {
        cap >> frame;
        if (!frame.empty()) {
            cv::flip(frame, frame, 1); 
            cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB); 

            glBindTexture(GL_TEXTURE_2D, cameraTexture);
            
            // FIX LỖI MÀN HÌNH ĐEN
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1); 

            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, frame.cols, frame.rows, 0, GL_RGB, GL_UNSIGNED_BYTE, frame.ptr());
        }
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, cameraTexture);
    glColor3f(1.0f, 1.0f, 1.0f); 

    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-2.2f, -1.6f, -2.1f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(2.2f, -1.6f, -2.1f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(2.2f, 1.6f, -2.1f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-2.2f, 1.6f, -2.1f);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    // ==========================================

    // Vẽ từng hạt hiệu ứng
    for (const auto& p : particles) {
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glColor4f(p.r, p.g, p.b, p.life); 

        if (p.type == 1) {
            glutSolidSphere(0.018, 8, 8);
        } 
        else if (p.type == 2) {
            glRotatef(180, 0, 0, 1);
            glutSolidCone(0.04, 0.09, 4, 1);
        } 
        else if (p.type == 3) {
            glScalef(1.0f, 3.2f, 1.0f);
            glutSolidCube(0.012);
        }
        else if (p.type == 4) {
            // Hiệu ứng Wow: Vẽ khối vòng xuyến (Torus) đại diện cho sự bất ngờ
            glRotatef((p.life * 1000), 1, 1, 0); // Hiệu ứng tự xoay vòng vòng
            glutSolidTorus(0.015, 0.04, 10, 10);
        }
        glPopMatrix();
    }
    glutSwapBuffers();
}

// Bắt sự kiện BÀN PHÍM
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case ' ':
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
        case '1':
            std::cout << "[Live Event] Kích hoạt: VỖ TAY & PHÁO HOA 🎉" << std::endl;
            triggerFirework();
            break;
        case '2':
            std::cout << "[Live Event] Kích hoạt: CƯỜI & THẢ TIM ❤️" << std::endl;
            triggerHeart();
            break;
        case '3':
            std::cout << "[Live Event] Kích hoạt: KHÓC & NƯỚC MẮT RƠI 😭" << std::endl;
            triggerCry();
            break;
        case '4':
            std::cout << "[Live Event] Kích hoạt: BẤT NGỜ & VÒNG SÁNG ✨" << std::endl;
            triggerWow();
            break;
        case 27:
            if (cap.isOpened()) cap.release(); 
            exit(0);
    }
}

// Bắt sự kiện CHUỘT (Backup khi phím lỗi)
void mouse(int button, int state, int x, int y) {
    if (state == GLUT_DOWN) {
        if (button == GLUT_LEFT_BUTTON) {
            std::cout << "[Live Event] Kích hoạt Chuột Trái: VỖ TAY & PHÁO HOA 🎉" << std::endl;
            triggerFirework();
        } 
        else if (button == GLUT_RIGHT_BUTTON) {
            std::cout << "[Live Event] Kích hoạt Chuột Phải: CƯỜI & THẢ TIM ❤️" << std::endl;
            triggerHeart();
        }
        else if (button == GLUT_MIDDLE_BUTTON) {
            std::cout << "[Live Event] Kích hoạt Chuột Giữa: KHÓC 😭" << std::endl;
            triggerCry();
        }
    }
}

void initOpenGL(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(950, 700);
    glutCreateWindow("Live Media Mixer");

    glEnable(GL_DEPTH_TEST);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.04f, 0.04f, 0.05f, 1.0f); 

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, 950.0 / 700.0, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse); // Kích hoạt sự kiện chuột
    glutTimerFunc(25, updateEffects, 0); 
}

int main(int argc, char** argv) {
    initOpenGL(argc, argv);
    initOpenAL();
    initCamera(); 

    std::cout << "\n=================================================================" << std::endl;
    std::cout << "  DỰ ÁN: LIVE MEDIA MIXER - ĐOÀN DUY ANH (20233826) & NGUYỄN THỊ MAI CHINH  " << std::endl;
    std::cout << "=================================================================" << std::endl;
    std::cout << "-> Nhấn [Phím Space] để BẬT / TẮT luồng nhạc nền Funny BGM có sẵn." << std::endl;
    std::cout << "-> Nhấn [Phím 1] hoặc [Click Chuột Trái] để chèn âm thanh HandClap + Pháo hoa 🎉" << std::endl;
    std::cout << "-> Nhấn [Phím 2] hoặc [Click Chuột Phải] để chèn âm thanh Laugh    + Thả Tim ❤️" << std::endl;
    std::cout << "-> Nhấn [Phím 3] hoặc [Click Chuột Giữa] để chèn âm thanh Cry      + Icon Khóc 😭" << std::endl;
    std::cout << "-> Nhấn [Phím 4] để duoc ninh" << std::endl;
    std::cout << "=================================================================" << std::endl;

    glutMainLoop(); 
    return 0;
}