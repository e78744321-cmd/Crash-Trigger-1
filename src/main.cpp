
#include <smjs.object-collab/include/object_collab.hpp>
using namespace object_collab::prelude;

#include <Geode/Geode.hpp>
using namespace geode::prelude;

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
            return "Exit (Keep GameManager)";

        case NullptrDeref:
            return "Exit Game";

        case ProperExit:
            return "Safely Exit";

        case BSOD:
            return "Exit Game (Android Safe)";

        case DeleteModGet:
            return "Exit (Keep Mod)";

        case DeleteLoader:
            return "Exit (Keep Loader)";

        case RemovePlayer:
            return "Exit (Keep Player)";

        case DeletePlayLayer:
            return "Exit (Keep PlayLayer)";

        default:
            return "Unknown";
    }
}

class $object(CrashTrigger, EffectGameObject) {
public:
    CrashTrigger(ObjectInfo* info)
        : CustomObject(
            info,
            ObjectTraits::builder()
                .gameObjectType(GameObjectType::Modifier)
                .ignoreEditorDuration(true)
                .isEditorSpawnableTrigger(false)
                .build()
        ) {}

    void postInit() {
        this->setHitbox({1, 1});
    }

    void triggerObject(
        GJBaseGameLayer* layer,
        int uniqueID,
        gd::vector<int> const* remapKeys
    ) {
        switch ((CrashType)m_crashType) {
            case CrashType::DeleteGameManager: {
                auto gm = GameManager::get();

                if (gm) {
                    log::info("GameManager preserved");
                }

                utils::game::exit(true);
                break;
            }

            case CrashType::NullptrDeref:
            case CrashType::BSOD:
            case CrashType::DeleteModGet:
            case CrashType::DeleteLoader:
            case CrashType::RemovePlayer:
            case CrashType::DeletePlayLayer: {
                // Android-safe exit.
                // No game objects are deleted.
                utils::game::exit(true);
                break;
            }

            case CrashType::ProperExit: {
                utils::game::exit(true);
                break;
            }

            default:
                break;
        }
    }

    static PopupOptions getEditObjectConfig(
        const Selected& selected
    ) {
        EnumMenu::EnumAliasList things;

        for (size_t i = 0;
             i < (size_t)CrashType::Last;
             i++) {
            things.emplace_back(
                crashTypeToString((CrashType)i),
                utils::numToString(i)
            );
        }

        return PopupConfig::builder()
            .title("Crash Trigger")
            .info(
                InfoPopup::builder()
                    .title("Help")
                    .description(
                        "Closes Geometry Dash without "
                        "deleting GameManager or Geode objects."
                    )
                    .build()
            )
            .triggerToggles(true)
            .menu(
                EnumMenu::builder()
                    .id("type"_spr)
                    .title("Exit Type")
                    .values(std::move(things))
                    .onValue(
                        [](const std::string& value,
                           const Selected& selected,
                           Popup* popup) {
                            applyValueToSelected(
                                selected,
                                &CrashTrigger::m_crashType,
                                utils::numFromString<int>(value)
                                    .unwrapOr(0)
                            );
                        }
                    )
                    .currentValue(
                        [](const Selected& selected,
                           Popup* popup) {
                            int value =
                                getCommonValueOrDefault(
                                    selected,
                                    &CrashTrigger::m_crashType
                                );

                            return crashTypeToString(
                                (CrashType)value
                            );
                        }
                    )
                    .build()
            )
            .build();
    }

    std::vector<std::string> getObjectDetails() {
        return DetailsBuilder::builder()
            .field(
                "Crash Type",
                crashTypeToString((CrashType)m_crashType)
            )
            .build();
    }

    static CrashTrigger* create(ObjectInfo* info) {
        return new CrashTrigger(info);
    }

    int m_crashType =
        (int)CrashType::DeleteGameManager;
};

$on_mod(Loaded) {
    ObjectAPI::registerObject(
        ObjectInfo::builder()
            .id("crash_trigger"_spr)
            .sprite("crash_trigger.png"_spr)
            .construction(
                ComplexObject::builder()
                    .factory(CrashTrigger::create)
                    .customProperties({
                        PropertyInterface::from(
                            140,
                            &CrashTrigger::m_crashType,
                            (int)CrashType::DeleteGameManager
                        )
                    })
                    .build()
            )
            .editObject(
                CrashTrigger::getEditObjectConfig
            )
            .editorTab(EditorTab::Triggers)
            .build()
    );
}
