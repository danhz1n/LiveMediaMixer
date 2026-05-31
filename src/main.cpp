#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <string>
#include <cstdio> // Bổ sung thư viện để gọi lệnh hệ thống
#include <AL/al.h>
#include <AL/alc.h>
#include <GL/glut.h>
#include <opencv2/opencv.hpp>

#include "wav_loader.hpp"

// Cấu trúc quản lý hạt hiệu ứng
struct Particle {
    float x, y, z;
    float vx, vy, vz;
    float r, g, b;
    float life;
    int type; 
};

std::vector<Particle> particles;

// Quản lý Âm thanh và Hình ảnh
ALuint bufferBGM, bufferClap, bufferLaugh, bufferCry, bufferWow;
ALuint sourceBGM, sourceClap, sourceLaugh, sourceCry, sourceWow;
cv::VideoCapture cap;
GLuint cameraTexture;

int mediaMode = 1; // 1 = Webcam, 2 = Video
std::string videoFilePath = "";

// ==========================================
// HÀM MỚI: Mở hộp thoại chọn file của Ubuntu
// ==========================================
std::string openFileDialog() {
    std::string result = "";
    // Gọi hộp thoại hệ thống Zenity chỉ lọc các file video
    FILE* pipe = popen("zenity --file-selection --title=\"Chọn Video để phát Livestream\" --file-filter=\"Video files | *.mp4 *.avi *.mkv *.mov\"", "r");
    
    if (!pipe) {
        std::cerr << "[LỖI] Không thể mở hộp thoại chọn file!" << std::endl;
        return "";
    }
    
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        result += buffer;
    }
    pclose(pipe);

    // Xóa ký tự xuống dòng (\n) ở cuối chuỗi đường dẫn
    if (!result.empty() && result[result.length() - 1] == '\n') {
        result.erase(result.length() - 1);
    }
    return result;
}

void initOpenAL() {
    ALCdevice* device = alcOpenDevice(NULL);
    if (!device) return;
    ALCcontext* context = alcCreateContext(device, NULL);
    alcMakeContextCurrent(context);

    alGenSources(1, &sourceBGM); alGenSources(1, &sourceClap);
    alGenSources(1, &sourceLaugh); alGenSources(1, &sourceCry); alGenSources(1, &sourceWow); 

    bufferBGM   = loadWav("assets/Funny.wav");
    bufferClap  = loadWav("assets/HandClap.wav");
    bufferLaugh = loadWav("assets/Laugh.wav");
    bufferCry   = loadWav("assets/Cry.wav");
    bufferWow   = loadWav("assets/wow_final.wav"); 

    if (bufferBGM) {
        alSourcei(sourceBGM, AL_BUFFER, bufferBGM);
        alSourcei(sourceBGM, AL_LOOPING, AL_TRUE); 
        alSourcef(sourceBGM, AL_GAIN, 1.0f);      
    }
    alSourcef(sourceWow, AL_GAIN, 3.0f); 
}

void initCamera() {
    if (mediaMode == 1) {
        cap.open(0, cv::CAP_V4L2); 
        if (!cap.isOpened()) cap.open(1, cv::CAP_V4L2);
    } else {
        cap.open(videoFilePath);
    }

    if (!cap.isOpened()) std::cerr << "[LỖI] Không thể mở nguồn hình ảnh!" << std::endl;
    else std::cout << "[OK] Nguồn hình ảnh đã sẵn sàng." << std::endl;

    glGenTextures(1, &cameraTexture);
    glBindTexture(GL_TEXTURE_2D, cameraTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void stopAllEffects() {
    particles.clear(); 
    alSourceStop(sourceClap); alSourceStop(sourceLaugh);
    alSourceStop(sourceCry); alSourceStop(sourceWow);
}

void triggerFirework() {
    stopAllEffects();
    if (bufferClap) { alSourcei(sourceClap, AL_BUFFER, bufferClap); alSourcePlay(sourceClap); }
    for (int i = 0; i < 80; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = (rand() % 100) / 100.0f; p.z = -2.0f;
        float angle = (rand() % 360) * 3.14159f / 180.0f; float speed = (rand() % 100) / 2500.0f + 0.015f;
        p.vx = cos(angle) * speed; p.vy = sin(angle) * speed; p.vz = 0.0f;
        p.r = (rand() % 100) / 100.0f; p.g = (rand() % 100) / 100.0f; p.b = (rand() % 100) / 100.0f;
        p.life = 1.0f; p.type = 1; particles.push_back(p);
    }
}

void triggerHeart() {
    stopAllEffects();
    if (bufferLaugh) { alSourcei(sourceLaugh, AL_BUFFER, bufferLaugh); alSourcePlay(sourceLaugh); }
    for (int i = 0; i < 12; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = -1.5f; p.z = -2.0f;
        p.vx = (rand() % 40 - 20) / 2000.0f; p.vy = (rand() % 40) / 2000.0f + 0.02f; p.vz = 0.0f;
        p.r = 1.0f; p.g = 0.15f; p.b = 0.3f; p.life = 1.0f; p.type = 2; particles.push_back(p);
    }
}

void triggerCry() {
    stopAllEffects();
    if (bufferCry) { alSourcei(sourceCry, AL_BUFFER, bufferCry); alSourcePlay(sourceCry); }
    for (int i = 0; i < 25; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = 1.5f; p.z = -2.0f;
        p.vx = 0.0f; p.vy = -((rand() % 40) / 2000.0f + 0.025f); p.vz = 0.0f;
        p.r = 0.15f; p.g = 0.55f; p.b = 1.0f; p.life = 1.0f; p.type = 3; particles.push_back(p);
    }
}

void triggerWow() {
    stopAllEffects();
    if (bufferWow) { alSourcei(sourceWow, AL_BUFFER, bufferWow); alSourcePlay(sourceWow); }
    for (int i = 0; i < 15; i++) {
        Particle p;
        p.x = (rand() % 200 - 100) / 100.0f; p.y = (rand() % 200 - 100) / 100.0f; p.z = -2.0f;
        p.vx = (rand() % 20 - 10) / 2000.0f; p.vy = (rand() % 20 - 10) / 2000.0f; p.vz = 0.0f;
        p.r = 1.0f; p.g = 0.8f; p.b = 0.0f; p.life = 1.0f; p.type = 4; particles.push_back(p);
    }
}

void updateEffects(int value) {
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].vx; particles[i].y += particles[i].vy; particles[i].life -= 0.018f;
        if (particles[i].life <= 0.0f) particles.erase(particles.begin() + i); else i++;
    }
    glutPostRedisplay();
    glutTimerFunc(25, updateEffects, 0);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity(); gluLookAt(0.0f, 0.0f, 3.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    cv::Mat frame;
    if (cap.isOpened()) {
        cap >> frame;
        if (frame.empty() && mediaMode == 2) {
            cap.set(cv::CAP_PROP_POS_FRAMES, 0); cap >> frame; 
        }
        if (!frame.empty()) {
            if (mediaMode == 1) cv::flip(frame, frame, 1); 
            cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB); 
            glBindTexture(GL_TEXTURE_2D, cameraTexture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1); 
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, frame.cols, frame.rows, 0, GL_RGB, GL_UNSIGNED_BYTE, frame.ptr());
        }
    }

    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, cameraTexture); glColor3f(1.0f, 1.0f, 1.0f); 
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-2.2f, -1.6f, -2.1f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(2.2f, -1.6f, -2.1f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(2.2f, 1.6f, -2.1f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-2.2f, 1.6f, -2.1f);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    for (const auto& p : particles) {
        glPushMatrix(); glTranslatef(p.x, p.y, p.z); glColor4f(p.r, p.g, p.b, p.life); 
        if (p.type == 1) glutSolidSphere(0.018, 8, 8);
        else if (p.type == 2) { glRotatef(180, 0, 0, 1); glutSolidCone(0.04, 0.09, 4, 1); }
        else if (p.type == 3) { glScalef(1.0f, 3.2f, 1.0f); glutSolidCube(0.012); }
        else if (p.type == 4) { glRotatef((p.life * 1000), 1, 1, 0); glutSolidTorus(0.015, 0.04, 10, 10); }
        glPopMatrix();
    }
    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case ' ':
            ALint state; alGetSourcei(sourceBGM, AL_SOURCE_STATE, &state);
            if (state == AL_PLAYING) alSourcePause(sourceBGM); else alSourcePlay(sourceBGM); break;
        case '1': triggerFirework(); break;
        case '2': triggerHeart(); break;
        case '3': triggerCry(); break;
        case '4': triggerWow(); break;
        case 27: if (cap.isOpened()) cap.release(); exit(0);
    }
}

void mouse(int button, int state, int x, int y) {
    if (state == GLUT_DOWN) {
        if (button == GLUT_LEFT_BUTTON) triggerFirework();
        else if (button == GLUT_RIGHT_BUTTON) triggerHeart();
        else if (button == GLUT_MIDDLE_BUTTON) triggerCry();
    }
}

void initOpenGL(int argc, char** argv) {
    glutInit(&argc, argv); glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(950, 700); glutCreateWindow("Live Media Mixer");
    glEnable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.04f, 0.04f, 0.05f, 1.0f); 
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(45.0, 950.0 / 700.0, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glutDisplayFunc(display); glutKeyboardFunc(keyboard); glutMouseFunc(mouse);
    glutTimerFunc(25, updateEffects, 0); 
}

int main(int argc, char** argv) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "        CHỌN NGUỒN PHÁT LIVESTREAM       " << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "1. Dung Camera (Webcam)" << std::endl;
    std::cout << "2. Chon File Video tu may tinh..." << std::endl;
    std::cout << "-> Nhap lua chon (1 hoac 2): ";
    std::cin >> mediaMode;

    if (mediaMode == 2) {
        std::cout << "\n-> Dang mo cua so chon file... (Vui long nhin tren man hinh)" << std::endl;
        videoFilePath = openFileDialog(); // Gọi hàm mở hộp thoại
        
        if (videoFilePath.empty()) {
            std::cerr << "\n[LỖI] Ban chua chon file hoac da bam Huy! Chuong trinh tu dong thoat." << std::endl;
            return 1; // Thoát nếu không chọn file
        }
        std::cout << "-> Da chon file: " << videoFilePath << std::endl;
    }
    
    std::cout << "\nDang khoi tao he thong, vui long doi..." << std::endl;

    initOpenGL(argc, argv); initOpenAL(); initCamera(); 

    std::cout << "\n=================================================================" << std::endl;
    std::cout << "  DỰ ÁN: LIVE MEDIA MIXER - ĐOÀN DUY ANH (20233826) & NGUYỄN THỊ MAI CHINH  " << std::endl;
    std::cout << "=================================================================" << std::endl;

    glutMainLoop(); 
    return 0;
}