#include <jni.h>
#include <cmath>
#include <sys/uio.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

bool aimbotEnabled = false;
int targetBone = 0;

// الأوفستات
#define OFFSET_LOCAL_PLAYER 0x1876C20
#define OFFSET_ENTITY_LIST 0x1934D80
#define OFFSET_PLAYER_IS_ALIVE 0x110
#define OFFSET_POS_X 0x068
#define OFFSET_POS_Y 0x06C
#define OFFSET_POS_Z 0x070

// أوفست الكاميرا (ممكن يحتاج تعديل حسب النسخة)
#define OFFSET_CAMERA_PITCH 0x1A0
#define OFFSET_CAMERA_YAW 0x1A4

struct Vector3 { float X, Y, Z; };

bool read_mem(int pid, uintptr_t address, void* buffer, size_t size) {
    struct iovec local = { buffer, size };
    struct iovec remote = { (void*)address, size };
    return process_vm_readv(pid, &local, 1, &remote, 1, 0) == size;
}

bool write_mem(int pid, uintptr_t address, void* buffer, size_t size) {
    struct iovec local = { buffer, size };
    struct iovec remote = { (void*)address, size };
    return process_vm_writev(pid, &local, 1, &remote, 1, 0) == size;
}

template<typename T> T Read(int pid, uintptr_t addr) {
    T val; read_mem(pid, addr, &val, sizeof(T)); return val;
}

uintptr_t get_module_base(int pid, const char* module_name) {
    char filename[64];
    snprintf(filename, sizeof(filename), "/proc/%d/maps", pid);
    FILE* fp = fopen(filename, "r");
    if (!fp) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, module_name)) {
            sscanf(line, "%lx-%*lx", &base);
            break;
        }
    }
    fclose(fp);
    return base;
}

void* aimbot_thread(void*) {
    while (true) {
        if (!aimbotEnabled) {
            usleep(100000);
            continue;
        }

        FILE* fp = popen("pidof com.dts.freefireth", "r");
        char pid_str[16] = {0};
        if (fp) { fgets(pid_str, sizeof(pid_str), fp); pclose(fp); }
        int pid = atoi(pid_str);
        if (pid <= 0) continue;

        uintptr_t base = get_module_base(pid, "libil2cpp.so");
        if (!base) continue;

        uintptr_t localPlayer = Read<uintptr_t>(pid, base + OFFSET_LOCAL_PLAYER);
        if (!localPlayer) continue;

        Vector3 myPos;
        myPos.X = Read<float>(pid, localPlayer + OFFSET_POS_X);
        myPos.Y = Read<float>(pid, localPlayer + OFFSET_POS_Y);
        myPos.Z = Read<float>(pid, localPlayer + OFFSET_POS_Z);

        uintptr_t entityList = Read<uintptr_t>(pid, base + OFFSET_ENTITY_LIST);
        if (!entityList) continue;

        float closestDist = 9999.0f;
        Vector3 bestTarget = {0,0,0};
        bool foundTarget = false;

        for (int i = 0; i < 50; i++) {
            uintptr_t entity = Read<uintptr_t>(pid, entityList + (i * 8));
            if (!entity) continue;

            bool isAlive = Read<bool>(pid, entity + OFFSET_PLAYER_IS_ALIVE);
            if (!isAlive) continue;

            Vector3 enemyPos;
            enemyPos.X = Read<float>(pid, entity + OFFSET_POS_X);
            enemyPos.Y = Read<float>(pid, entity + OFFSET_POS_Y);
            enemyPos.Z = Read<float>(pid, entity + OFFSET_POS_Z);

            if (targetBone == 0) enemyPos.Z += 1.8f;
            else if (targetBone == 1) enemyPos.Z += 1.5f;
            else if (targetBone == 2) enemyPos.Z += 1.2f;

            float dx = enemyPos.X - myPos.X;
            float dy = enemyPos.Y - myPos.Y;
            float dz = enemyPos.Z - myPos.Z;
            float dist = sqrt(dx*dx + dy*dy + dz*dz);

            if (dist < closestDist && dist > 1.0f) {
                closestDist = dist;
                bestTarget = enemyPos;
                foundTarget = true;
            }
        }

        if (foundTarget) {
            float deltaX = bestTarget.X - myPos.X;
            float deltaY = bestTarget.Y - myPos.Y;
            float deltaZ = bestTarget.Z - myPos.Z;
            float hyp = sqrt(deltaX*deltaX + deltaY*deltaY);

            float pitch = atan2(deltaZ, hyp) * (180.0f / 3.14159265f);
            float yaw = atan2(deltaY, deltaX) * (180.0f / 3.14159265f);

            write_mem(pid, localPlayer + OFFSET_CAMERA_PITCH, &pitch, sizeof(float));
            write_mem(pid, localPlayer + OFFSET_CAMERA_YAW, &yaw, sizeof(float));
        }

        usleep(10000);
    }
    return nullptr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_ff_esp_MenuOverlay_setAimbotState(JNIEnv *env, jobject thiz, jboolean state) {
    aimbotEnabled = state;
}

extern "C" JNIEXPORT void JNICALL
Java_com_ff_esp_MenuOverlay_setTargetBone(JNIEnv *env, jobject thiz, jint bone) {
    targetBone = bone;
}

__attribute__((constructor))
void init_aimbot() {
    pthread_t thread;
    pthread_create(&thread, nullptr, aimbot_thread, nullptr);
}
