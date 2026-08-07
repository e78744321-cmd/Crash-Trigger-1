#include <smjs.object-collab/include/object_collab.hpp>
using namespace object_collab::prelude;
#include <Geode/Geode.hpp>
using namespace geode::prelude;

#ifdef GEODE_IS_WINDOWS
inline bool isWine() {
	HMODULE hModule = GetModuleHandleA("ntdll.dll");
	if (!hModule) return false;
	FARPROC func = GetProcAddress(hModule, "wine_get_version");
	return func != nullptr;
}

/* Cringedows stuff */
#include <winternl.h>
#include <psapi.h>
typedef NTSTATUS(NTAPI *pdef_NtRaiseHardError)(NTSTATUS ErrorStatus, ULONG NumberOfParameters, ULONG UnicodeStringParameterMask OPTIONAL, PULONG_PTR Parameters, ULONG ResponseOption, PULONG Response);
typedef NTSTATUS(NTAPI *pdef_RtlAdjustPrivilege)(ULONG Privilege, BOOLEAN Enable, BOOLEAN CurrentThread, PBOOLEAN Enabled);
/* ================ */
#endif

#ifdef GEODE_IS_WINDOWS
#define BRKPNT __debugbreak()
#define NO_INLINE __declspec(noinline)
#else
#define BRKPNT __builtin_trap()
#define NO_INLINE __attribute__((noinline))
#endif

void bsod() {
#ifdef GEODE_IS_WINDOWS
    if (isWine()) {
        system("cmd /c start /unix echo c > /proc/sysrq-trigger");
    } else {
        BOOLEAN bEnabled;
        ULONG uResp;
        LPVOID lpFuncAddress = GetProcAddress(LoadLibraryA("ntdll.dll"), "RtlAdjustPrivilege");
        LPVOID lpFuncAddress2 = GetProcAddress(GetModuleHandle("ntdll.dll"), "NtRaiseHardError");
        pdef_RtlAdjustPrivilege NtCall = (pdef_RtlAdjustPrivilege)lpFuncAddress;
        pdef_NtRaiseHardError NtCall2 = (pdef_NtRaiseHardError)lpFuncAddress2;
        NTSTATUS NtRet = NtCall(19, TRUE, FALSE, &bEnabled);
        NtCall2(STATUS_FLOAT_MULTIPLE_FAULTS, 0, 0, 0, 6, &uResp);
    }
#endif
}

enum class CrashType {
    DeleteGameManager = 0,
    NullptrDeref,
    ProperExit,
    BSOD,
    DeleteModGet,
    DeleteLoader,
    RemovePlayer,
    DeletePlayLayer,
    Last,
};

std::string crashTypeToString(CrashType type) {
    switch (type) {
        using enum CrashType;

        case DeleteGameManager:
            return "Delete GameManager";
        case NullptrDeref:
            return "Dereference a nullptr";
        case ProperExit:
            return "Safely Exit :)";
        case BSOD:
            return "Blue Screen of Death.";
        case DeleteModGet:
            return "Delete Mod (Slowburn)";
        case DeleteLoader:
            return "Delete the Geode Loader (Slowburn)"; 
        case RemovePlayer:
            return "Remove Player";
        case DeletePlayLayer:
            return "Delete PlayLayer";
        default:
            return "Unknown";
    }
}

class $object(CrashTrigger, EffectGameObject) {
public:
    CrashTrigger(ObjectInfo *info) :
        CustomObject(info, ObjectTraits::builder().gameObjectType(GameObjectType::Modifier).ignoreEditorDuration(true).isEditorSpawnableTrigger(false).build()) {}

    void postInit() {
        this->setHitbox({1, 1});
    }

    void triggerObject(GJBaseGameLayer* layer, int uniqueID, gd::vector<int> const* remapKeys) {
        switch ((CrashType)m_crashType) {
            using enum CrashType;

            case DeleteGameManager: {
                auto a = GameManager::get();
                delete a;
                a->getGameVariable("067");
                break;
            }
            case NullptrDeref: {
                volatile char *b = nullptr;
                *b = 'b';
                break;
            }
            case ProperExit: {
                utils::game::exit(true);
                break;
            }
            case BSOD: {
                bsod();
                break;
            }
            case DeleteModGet: {
                auto rg = Mod::get();
                delete rg;
                break;
            }
            case DeleteLoader: {
                auto rggeregr = Loader::get();
                free(*reinterpret_cast<void**>(Loader::get()));
                break;
            }
            case RemovePlayer: {
                PlayLayer::get()->removeObjectFromSection(PlayLayer::get()->m_player1);
                break;
            }
            case DeletePlayLayer: {
                delete PlayLayer::get();
                break;
            }
            default: {
                // what
                break;
            }
        }

    }

    static PopupOptions getEditObjectConfig(const Selected &selected) {

        EnumMenu::EnumAliasList things;
        for (size_t i = 0; i < (size_t)CrashType::Last; i++) {
            things.emplace_back(crashTypeToString((CrashType)i), utils::numToString(i));
        }

        return PopupConfig::builder()
            .title("Crash Trigger")
            .info(InfoPopup::builder()
                .title("Help")
                .description("crashes the game, only ingame not in editor")
                .build()
            )
            .triggerToggles(true)
            .menu(EnumMenu::builder()
                .id("type"_spr)
                .title("How to Crash")
                .values(std::move(things))
                .onValue([](const std::string &value, const Selected &selected, Popup *popup) {
                    applyValueToSelected(selected, &CrashTrigger::m_crashType, utils::numFromString<int>(value).unwrapOr(0));
                })
                .currentValue([](const Selected& selected, Popup* popup) {
                    int thingy = getCommonValueOrDefault(selected, &CrashTrigger::m_crashType);
                    return crashTypeToString((CrashType)thingy);
                })
                .build()
            )
            .build();
    }

    std::vector<std::string> getObjectDetails() {
        return DetailsBuilder::builder()
            .field("Crash Type", crashTypeToString((CrashType)m_crashType))
            .build();
    }

    static CrashTrigger *create(ObjectInfo *info) {
        return new CrashTrigger(info);
    }

    int m_crashType = (int)CrashType::DeleteGameManager;
};

$on_mod(Loaded) {
    ObjectAPI::registerObject(ObjectInfo::builder()
        .id("crash_trigger"_spr)
        .sprite("crash_trigger.png"_spr)
        .construction(ComplexObject::builder()
            .factory(CrashTrigger::create)
            .customProperties({
                PropertyInterface::from(140, &CrashTrigger::m_crashType, (int)CrashType::DeleteGameManager)
            })
            .build()
        )
        .editObject(CrashTrigger::getEditObjectConfig)
        .editorTab(EditorTab::Triggers)
        .build());
}