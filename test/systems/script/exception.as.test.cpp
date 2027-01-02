#include <catch2/catch_all.hpp>
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::MessageMatches;
import std;
import stay3;
import stay3.test_helper;

struct merged_error_exception: std::exception {
    std::string message;

    merged_error_exception(const std::vector<st::script_error> &errors) {
        std::stringstream ss;
        for(const auto &error: errors) {
            ss << error.what() << "\n---\n";
        }
        message = ss.str();
    }

    [[nodiscard]] const char *what() const noexcept override {
        return message.c_str();
    }
};

struct abort_after_n {
    std::uint32_t max_turns{};
    std::uint32_t current_turns{};

    abort_after_n(std::uint32_t turns): max_turns{turns} {}

    static void update(st::seconds, st::tree_context &ctx) {
        auto &status = ctx.vars().get<st::script::status>();
        const auto &errors = status.last_frame_errors();
        if(!errors.empty()) {
            if(!status.did_error_occur()) {
                throw st::test_exception{"Flag not set"};
            }
            throw merged_error_exception{errors};
        }
    }

    st::sys_run_result post_update(st::seconds, st::tree_context &) {
        return ++current_turns > max_turns
                   ? st::sys_run_result::exit
                   : st::sys_run_result::noop;
    }
};

template<st::script::id id = st::script::id{0}>
struct create_scripts_at_frame {
    std::size_t frame;
    std::size_t current_frame{};
    std::size_t amount;

    // NOLINTNEXTLINE(*-easily-swappable-parameters)
    create_scripts_at_frame(std::size_t frame, std::size_t amount)
        : frame{frame}, amount{amount} {}

    void start(st::tree_context &ctx) {
        if(frame == 0) { create(ctx); }
    }

    void update(st::seconds, st::tree_context &ctx) {
        ++current_frame;
        if(current_frame == frame + 1 && frame != 0) {
            create(ctx);
        }
    }

    void create(st::tree_context &ctx) {
        auto &reg = ctx.ecs();
        auto &node = ctx.root();
        for(auto i = 0u; i < amount; ++i) {
            const auto en = node.entities().create();
            reg.emplace<st::script::comp<id>>(en);
        }
    }
};

template<st::script::id id = st::script::id{0}>
void run_throwable_script(
    std::string source,
    // NOLINTBEGIN(*-easily-swappable-parameters)
    std::uint32_t run_frames = 5,
    std::size_t create_at_frame = 2,
    std::size_t script_amount = 3) {
    // NOLINTEND(*-easily-swappable-parameters)
    st::app_launcher launcher;
    auto &systems = launcher.systems();
    systems.add<abort_after_n>(run_frames)
        .run_as<st::sys_type::post_update>()
        .run_as<st::sys_type::update>(st::sys_priority::lowest);
    systems.add<create_scripts_at_frame<id>>(create_at_frame, script_amount)
        .template run_as<st::sys_type::start>(st::sys_priority::lowest)
        .template run_as<st::sys_type::update>();
    launcher.get_app()
        .add_script_system(
            st::script::source_list{}.memory_source<id>(std::move(source)));
    launcher.launch();
}

#define MUST_THROWS_SUBSTR(source, msg) \
    REQUIRE_THROWS_MATCHES(run_throwable_script(source), merged_error_exception, \
                           MessageMatches(ContainsSubstring(msg)));

TEST_CASE("All exceptions") {
    SECTION("Compile errors") {
        const char *source = R"(class Test { int a = "this is an error right?"; })";
        MUST_THROWS_SUBSTR(source, "Failed to compile");
    }

    SECTION("Missing metadata") {
        SECTION("component") {
            const char *source = R"(class Test {})";
            MUST_THROWS_SUBSTR(source, "No type contains metadata");
        }
    }
    SECTION("Constructor throws") {
        const char *source = R"(
[component]
class Test {
    Test() {
        throw("Hello, world");
    }
}
)";
        MUST_THROWS_SUBSTR(source, "Throws \"Hello, world\"");
    }
    SECTION("Call throwing host func") {
        // TODO: Expose a throwable function from host, then trigger it from here.
    }
}

#undef MUST_THROWS_SUBSTR