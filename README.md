# telegram-spoiler-imgui

Виджет текстовых спойлеров для **Dear ImGui на C++17**. До раскрытия вместо букв видна движущаяся пыль на фоне самого сообщения, без отдельной плашки. Клик открывает текст круговой волной из точки нажатия, а не снимает маску сразу со всей строки. Это самостоятельная реализация в стиле Telegram, не официальный компонент Telegram.

![Спойлер во время раскрытия: часть сообщения уже видна, справа остаются частицы](docs/screenshots/02-revealing.png)

## Подключение

Добавьте эту библиотеку в исходники приложения, например в `third_party/telegram-spoiler-imgui`. Если в вашем CMake уже есть цель `imgui`, используйте её, чтобы не собрать вторую копию Dear ImGui:

```cmake
set(TG_SPOILER_IMGUI_TARGET imgui CACHE STRING "Existing Dear ImGui target")
add_subdirectory(third_party/telegram-spoiler-imgui)
target_link_libraries(my_app PRIVATE telegram_spoiler::imgui)
```

Без готовой цели можно передать `-DTG_SPOILER_IMGUI_DIR=/путь/к/imgui`. Если не задать ни цель, ни каталог, CMake скачает проверенную версию **v1.91.9b**. Другие версии не входят в эту проверку. Виджет рисуется через обычный `ImDrawList`; GLFW, браузер, WebAssembly и отдельные шейдеры для интеграции **не нужны**.

## Первый спойлер

```cpp
#include <telegram_spoiler/imgui_spoiler.hpp>

struct MessageView {
    tg::spoiler::State address; // хранить между кадрами, отдельно на сообщение

    void Draw() {
        ImGui::TextUnformatted("Meeting point:");
        ImGui::SameLine();
        tg::spoiler::Text("##address", "North entrance", address);
        if (ImGui::Button("Hide again"))
            address.Reset();
    }
};
```

Вызывайте `Draw()` между `ImGui::Begin()` и `ImGui::End()` внутри обычного кадра. Нескольким сообщениям в одном окне нужны уникальные ID (например, оборачивайте каждое в `ImGui::PushID(message_id)` / `PopID()`). Для русскоязычного текста добавьте в ImGui шрифт с кириллицей.

- [Руководство: стили, перенос, группы, управление с клавиатуры](docs/usage.md)
- [Демо и проверка: полный экран до, во время и после раскрытия](docs/demo.md)
- [Исходный JS-проект](https://github.com/illussioon/Telegram-Spoiler-JS)

**Что скрывается:** только изображение текста. Исходная строка по-прежнему находится в приложении. Не используйте спойлер для контроля доступа.
