#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

#include "shooter.h"

using namespace godot;

void initialize_kosss(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    // Runtime classes don't run their game logic inside the editor.
    GDREGISTER_RUNTIME_CLASS(Player);
    GDREGISTER_RUNTIME_CLASS(Bullet);
    GDREGISTER_RUNTIME_CLASS(Enemy);
    GDREGISTER_RUNTIME_CLASS(Game);
}

void uninitialize_kosss(ModuleInitializationLevel) {}

extern "C" GDExtensionBool GDE_EXPORT kosss_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_kosss);
    init_obj.register_terminator(uninitialize_kosss);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
