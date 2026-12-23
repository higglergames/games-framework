#include "camera_move_tests.hpp"
#include "game_clock_tests.hpp"
#include "icon_file_tests.hpp"
#include "interface_file_tests.hpp"
#include "interface_transform_tests.hpp"
#include "language_texts_tests.hpp"
#include "model_look_tests.hpp"
#include "settings_file_tests.hpp"
#include "shake_tests.hpp"
#include "user_language_tests.hpp"
#include "values_file_tests.hpp"

int main()
{
    TestSuite suite;

    add_camera_move_tests(suite);
    add_game_clock_tests(suite);
    add_icon_file_tests(suite);
    add_interface_file_tests(suite);
    add_interface_transform_tests(suite);
    add_language_texts_tests(suite);
    add_model_look_tests(suite);
    add_settings_file_tests(suite);
    add_shake_tests(suite);
    add_user_language_tests(suite);
    add_values_file_tests(suite);

    return suite.run();
}
