#include <catch2/catch_all.hpp>
import std;
import stay3;
using namespace st;

struct script_id {
    static inline script::id bird_file{0};
    static inline script::id bird_mem{0};
};

struct sys {
    static void start(tree_context &ctx) {
        add_scripts(ctx);
    }

    static void add_scripts(tree_context &ctx) {
        auto &&registrar = ctx.vars().get<script::registrar>();
        std::filesystem::path file{"./assets/scripts/bird.as"};
        script_id::bird_file = registrar.from_file(file, "bird_file");
        script_id::bird_mem = registrar.from_memory(
            read_file_as_str(file), "bird_mem");
    }

    static sys_run_result post_update(float, tree_context &ctx) {
        const auto &scripts = ctx.vars().get<script::status>();
        REQUIRE_FALSE(scripts.did_error_occur());
        return sys_run_result::exit;
    }
};

TEST_CASE("Smoke test") {
    app_launcher app{};
    app.systems()
        .add<sys>()
        .run_as<sys_type::start>()
        .run_as<sys_type::post_update>();
    REQUIRE_NOTHROW(app.launch());
}