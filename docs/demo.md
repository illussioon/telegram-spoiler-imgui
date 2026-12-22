# Запуск примера и проверка эффекта

Одно и то же окно из [demo/scene.cpp](../demo/scene.cpp) работает в нативном и браузерном примерах. Щёлкните слева или справа на пыли: текст должен появляться с выбранной стороны. **Hide again** восстанавливает маску, **Slow motion** замедляет волну, **Reduced motion** останавливает пыль и открывает текст без анимации.

## Три последовательных состояния

Это полные, необрезанные кадры 960 × 600 из Chromium: в браузере выполняется скомпилированный C++ / WebAssembly, а WebGL выводит списки рисования настоящего Dear ImGui. Это не HTML-копия виджета.

1. **До клика.** Вместо обеих строк видна пыль на фоне сообщения, без отдельной синей плашки.
   ![Скрытые строки](screenshots/01-hidden.png)
2. **Во время раскрытия.** При клике слева появилось начало обеих строк; продолжение всё ещё под маской. Для этого кадра включён Slow motion.
   ![Частичное раскрытие](screenshots/02-revealing.png)
3. **После.** Сообщение целиком читается, а внизу виден статус REVEALED.
   ![Полностью раскрытый текст](screenshots/03-revealed.png)

## Нативное окно (CMake, GLFW и OpenGL)

Требуются CMake 3.16+, компилятор C++17 и development-пакеты GLFW 3.3+ и OpenGL. Для Linux подойдут, например, `libglfw3-dev` и `libgl-dev` в Debian. Из корня репозитория:

```sh
cmake -S . -B build -DTELEGRAM_SPOILER_BUILD_DEMO=ON -DTELEGRAM_SPOILER_BUILD_TESTS=ON
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
cd ..
./build/demo/telegram_spoiler_demo
```

В первоначальной облачной проверке нативное демо **собралось и слинковалось** (GCC 14.2, GLFW 3.4, Linux), а headless-тест CTest прошёл. Нативное окно на дисплее не проверялось: скриншоты выше сняты с работающего WebAssembly/WebGL-примера.

После исправления фона C++17 headless-тест (GCC) и браузерная проверка в Chrome for Testing 151.0.7922.34 повторно пройдены. На кадре со скрытым текстом основной цвет между частицами совпадает с фоном сообщения: RGB (34, 52, 68). В прежнем варианте под частицами была плашка RGB (55, 93, 119).

В многоконфигурационном генераторе исполняемый файл лежит в каталоге конфигурации (например, `build/demo/Release`). Для автономной сборки без загрузки Dear ImGui укажите `-DTG_SPOILER_IMGUI_DIR=/path/to/imgui`. Если используется внешняя цель ImGui, для нативного демо нужен ещё и каталог исходников этой же версии с папкой `backends/`.

## То же окно в браузере

Установите Python 3, [WASI SDK 25 для вашей платформы](https://github.com/WebAssembly/wasi-sdk/releases/tag/wasi-sdk-25) и подготовьте каталог [Dear ImGui v1.91.9b](https://github.com/ocornut/imgui/tree/v1.91.9b). Из корня:

```sh
python3 demo/build_web.py --wasi-sdk /path/to/wasi-sdk --imgui /path/to/imgui --output build/web
python3 -m http.server 8000 --bind 127.0.0.1 --directory build/web
```

Откройте <http://127.0.0.1:8000/>. Сервер только раздаёт статические файлы; выполнение и ввод происходят в браузере. Пример не использует CDN. Нужны WebAssembly и WebGL. Переносите весь каталог вывода, включая шрифт и уведомление о его лицензии.

## Воспроизвести скриншоты

```sh
python3 -m pip install playwright
python3 -m playwright install chromium
python3 demo/verify_browser.py --site build/web --screens build/verified-screens
```

При необходимости укажите `--chromium /path/to/chrome`. Скрипт поднимает HTTP-сервер на loopback со случайным портом и закрывает его после проверки. Проверяются клик, промежуточная фаза, повторное скрытие, уменьшение движения, Enter и узкое окно 390 px. Утверждений про Safari, мобильный GPU или частоту кадров на физических устройствах эта проверка не даёт.
