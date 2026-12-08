// BunnyEars.asi — рисует ушки (dff + txd из папки BunnyEars в корне игры) на голове игрока.
// GTA SA 1.0 US, plugin-sdk (https://github.com/DK22Pac/plugin-sdk), 32-bit (Win32), Release.
// НЕ ПРОВЕРЕНО в игре: писалось без возможности запустить.
#include "plugin.h"
#include "CPed.h"
#include "CWorld.h"
#include "CPlayerPed.h"
#include "RenderWare.h"
#include <string>
#include <fstream>
#include <windows.h>

using namespace plugin;

static const int BONE_HEAD = 5;

struct Settings {
    bool  enabled = true;
    float ox = 0.0f, oy = 0.0f, oz = 0.0f;   // смещение относительно кости головы
    float rx = 0.0f, ry = 0.0f, rz = 0.0f;   // поворот в градусах
    float scale = 1.0f;
};

class BunnyEars {
public:
    static inline RpClump*         clump = nullptr;
    static inline RwTexDictionary* txd   = nullptr;
    static inline bool             tried = false;
    static inline Settings         cfg;
    static inline std::string      dir;      // <корень игры>\BunnyEars\
    static inline DWORD            lastIni = 0;

    BunnyEars() {
        Events::pedRenderEvent += Render;
        Events::shutdownRwEvent += Unload;
    }

    static void Log(const std::string& s) {
        std::ofstream f(dir + "BunnyEars.log", std::ios::app);
        f << s << "\n";
    }

    static float Ini(const char* key, float def) {
        char buf[64];
        GetPrivateProfileStringA("Ears", key, "", buf, sizeof(buf), (dir + "BunnyEars.ini").c_str());
        return buf[0] ? (float)atof(buf) : def;
    }

    static void ReloadIni() {
        cfg.enabled = Ini("Enabled", 1) != 0;
        cfg.ox = Ini("OffsetX", 0); cfg.oy = Ini("OffsetY", 0); cfg.oz = Ini("OffsetZ", 0);
        cfg.rx = Ini("RotX", 0);    cfg.ry = Ini("RotY", 0);    cfg.rz = Ini("RotZ", 0);
        cfg.scale = Ini("Scale", 1);
    }

    static void Load() {
        tried = true;
        char exe[MAX_PATH];
        GetModuleFileNameA(NULL, exe, MAX_PATH);
        std::string p = exe;
        dir = p.substr(0, p.find_last_of("\\/") + 1) + "BunnyEars\\";
        Log("Load: dir=" + dir);
        ReloadIni();

        // TXD
        std::string txdPath = dir + "BunnyEars_READY.txd";
        if (RwStream* s = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, txdPath.c_str())) {
            if (RwStreamFindChunk(s, rwID_TEXDICTIONARY, nullptr, nullptr))
                txd = RwTexDictionaryStreamRead(s);
            RwStreamClose(s, nullptr);
        }
        Log(txd ? "TXD loaded" : "TXD FAILED");
        if (!txd) return;

        // DFF (текстуры ищутся в текущем словаре)
        RwTexDictionary* prev = RwTexDictionaryGetCurrent();
        RwTexDictionarySetCurrent(txd);
        std::string dffPath = dir + "BunnyEars_READY.dff";
        if (RwStream* s = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, dffPath.c_str())) {
            if (RwStreamFindChunk(s, rwID_CLUMP, nullptr, nullptr))
                clump = RpClumpStreamRead(s);
            RwStreamClose(s, nullptr);
        }
        RwTexDictionarySetCurrent(prev);
        Log(clump ? "DFF loaded" : "DFF FAILED");
    }

    static void Render(CPed* ped) {
        if (!ped || ped != FindPlayerPed(-1)) return;
        if (!tried) Load();
        DWORD now = GetTickCount();
        if (now - lastIni > 1000) { lastIni = now; ReloadIni(); }   // правишь ini — видишь сразу
        if (!clump || !cfg.enabled) return;

        RpClump* pedClump = (RpClump*)ped->m_pRwObject;
        if (!pedClump) return;
        RpHAnimHierarchy* h = GetAnimHierarchyFromSkinClump(pedClump);
        if (!h) return;
        int idx = RpHAnimIDGetIndex(h, BONE_HEAD);
        if (idx < 0) return;
        RwMatrix* bones = RpHAnimHierarchyGetMatrixArray(h);
        RwMatrix* pedLtm = RwFrameGetLTM(RpClumpGetFrame(pedClump));

        RwFrame*  frame = RpClumpGetFrame(clump);
        RwMatrix* fm    = RwFrameGetMatrix(frame);
        RwMatrixMultiply(fm, &bones[idx], pedLtm);   // кость -> мировые координаты

        RwV3d ax = {1, 0, 0}, ay = {0, 1, 0}, az = {0, 0, 1};
        RwV3d t = {cfg.ox, cfg.oy, cfg.oz};
        RwV3d s = {cfg.scale, cfg.scale, cfg.scale};
        RwMatrixTranslate(fm, &t, rwCOMBINEPRECONCAT);
        RwMatrixRotate(fm, &ax, cfg.rx, rwCOMBINEPRECONCAT);
        RwMatrixRotate(fm, &ay, cfg.ry, rwCOMBINEPRECONCAT);
        RwMatrixRotate(fm, &az, cfg.rz, rwCOMBINEPRECONCAT);
        RwMatrixScale(fm, &s, rwCOMBINEPRECONCAT);
        RwMatrixUpdate(fm);
        RwFrameUpdateObjects(frame);

        RpClumpRender(clump);
    }

    static void Unload() {
        if (clump) { RpClumpDestroy(clump); clump = nullptr; }
        if (txd)   { RwTexDictionaryDestroy(txd); txd = nullptr; }
        tried = false;
    }
} bunnyEars;
