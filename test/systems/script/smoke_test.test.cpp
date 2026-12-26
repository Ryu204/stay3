#include <catch2/catch_all.hpp>
import std;
import stay3;
using namespace st;

namespace {

constexpr script::id bird_file{0};
constexpr script::id bird_mem{1};

}; // namespace

struct sys {
    static sys_run_result post_update(float, tree_context &ctx) {
        const auto &scripts = ctx.vars().get<script::status>();
        REQUIRE_FALSE(scripts.did_error_occur());
        return sys_run_result::exit;
    }
};

TEST_CASE("Smoke test") {
    std::filesystem::path file{"./assets/scripts/bird.as"};
    app_launcher app{};
    app
        .get_app()
        .add_script_system(
            script::source_list<>{}
                .file_source<bird_file>(file, "bird_file")
                .memory_source<bird_mem>(read_file_as_str(file), "bird_mem"))
        .systems()
        .add<sys>()
        .run_as<sys_type::post_update>();
    REQUIRE_NOTHROW(app.launch());
}