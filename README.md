# DoomGeneric4: Doom для PS4 (doomgeneric + OpenOrbis)

Платформенный слой для [doomgeneric](https://github.com/ozkl/doomgeneric): вывод 1920x1080, геймпад DualShock 4.
Игровые данные: Freedoom Phase 1, Phase 2 и FreeDM.

## Структура
- `third_party/doomgeneric/` — движок (GPL-2.0), почти без изменений
- `src/doomgeneric_ps4.c` — видео, время, чтение геймпада, `main`
- `src/input_map.c` — раскладка кнопок (чистый C, тестируется на ПК)
- `tools/patch_sfo.py` — подставляет TITLE / TITLE_ID / CONTENT_ID в `param.sfo`
- `tests/` — тесты и «безголовый» запуск настоящего движка на ПК

## Что положить перед сборкой
1. `sce_sys/` (`param.sfo`, `icon0.png`) — уже лежат в проекте. Название и ID подменит `patch_sfo.py`.
2. `assets/freedoom1.wad`, `freedoom2.wad`, `freedm.wad`, `COPYING.txt`, `CREDITS.txt`.
   В GitHub Actions они скачиваются сами, локально кинь их вручную.

## Команды
- `make test` — тесты + движок на ПК (если есть `assets/freedoom1.wad`, он реально запускается на 300 кадров)
- `make pkg` — пакет для PS4 (нужен `OO_PS4_TOOLCHAIN`)

## Управление
| Кнопка | Действие |
|---|---|
| Левый стик | идти / стрейф |
| Правый стик, D-pad влево/вправо | поворот |
| R2 | огонь |
| Cross / Square | использовать (двери), подтвердить в меню |
| L2 | бег |
| L1 / R1 | предыдущее / следующее оружие |
| Triangle | карта |
| Options / Circle | меню / назад |
| Touchpad | яркость (гамма) |

Выбор WAD при запуске: без кнопок — Freedoom 1, удерживать L2 — Freedoom 2, удерживать R2 — FreeDM.

## Статус
- Движок и раскладка проверены на ПК. Код под PS4 (`doomgeneric_ps4.c`) на консоли ещё не запускался.
- Звука нет (движок собран без `FEATURE_SOUND`).
- Сохранения и конфиг: `/data/doomps4/`.

## Лицензии
Движок и этот код — GPL-2.0 (файл `LICENSE`): при раздаче пакета давай и исходники.
Freedoom — BSD-подобная лицензия, `COPYING.txt` и `CREDITS.txt` кладутся в пакет рядом с WAD.
