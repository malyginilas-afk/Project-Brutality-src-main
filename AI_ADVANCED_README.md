# PROJECT BRUTALITY - AI ADVANCED FEATURES (v5 - JUMPING + BYPASS STATIC COVER)

## Статус

✅ **Фича 1: Прыжки через препятствия**
- NPCs прыгают ТОЛЬКО когда путь заблокирован
- Автоматический расчёт угла и силы прыжка
- Кулдаун 2 сек между проверками

✅ **Фича 3: Обход статических укрытий (переработана)**
- NPCs могут игнорировать hint-ноды укрытия, заложенные в карте
- Выбирают позиции укрытия динамически в зависимости от ситуации
- Не привязаны к одному месту - активнее двигаются
- Черный список карт (HL2 кампания по умолчанию)

---

## ConVars для отладки

### Фича 1 (Прыжки)
```
ai_jump_enabled 1              // Вкл/выкл прыжки
ai_jump_max_height 72          // Макс высота препятствия (units)
ai_jump_debug 1                // Вывод в консоль
```

### Фича 3 (Обход статических укрытий)
```
ai_dynamic_cover_enabled 1          // Вкл/выкл игнорирование hint-нодов
ai_cover_map_blacklist "d1_,d2_,d3_"  // Карты, где использовать стандартные hint-ноды
ai_dynamic_cover_debug 1            // Вывод в консоль
```

---

## Быстрый старт

```
sv_cheats 1
map d1_canals_01

// Включить всё с отладкой:
ai_jump_enabled 1; ai_jump_debug 1; ai_dynamic_cover_enabled 1; ai_dynamic_cover_debug 1
```

---

## Файлы

- `ai_behavior_tactic_advanced.h` - Header (Фича 1 + 3)
- `ai_behavior_tactic_advanced_jumping.cpp` - Фича 1
- `ai_behavior_tactic_advanced_dynamic.cpp` - Фича 3
- `ai_behavior_tactic.cpp/h` - Интеграция в основную систему

---

## Интеграция в основной код

### SelectSchedule() - Фича 1

```cpp
if ( ai_jump_enabled.GetBool() )
{
    if ( m_advancedFeatures.CanJumpOverObstacle() )
    {
        if ( m_advancedFeatures.AttemptJumpPath() )
        {
            return SCHED_IDLE_STAND;  // NPC прыгнул
        }
    }
}
```

### SelectSchedule_TakeCover() - Фича 3

```cpp
// Игнорируем static hint-nodes на нестандартных картах
if ( m_advancedFeatures.BypassStaticCoverHints() )
{
    // Не использовать предплацированные укрытия
    // NPCs выбирают позиции динамически
    m_advancedFeatures.InvalidateCoverHints();
}
```

---

## Как это работает (Фича 3)

1. **Если включено (`ai_dynamic_cover_enabled 1`):**
   - NPCs игнорируют hint-ноды укрытия
   - Выбирают позиции укрытия на основе текущей позиции игрока/врага
   - Могут менять позиции укрытия, не привязаны к одному месту

2. **Если отключено (`ai_dynamic_cover_enabled 0`):**
   - NPCs используют стандартные hint-ноды HL2
   - Поведение как в оригинальной игре

3. **Черный список карт (`ai_cover_map_blacklist`):**
   - На картах из черного списка фича отключена
   - По умолчанию: HL2 кампания (`d1_,d2_,d3_`)

---

## Производительность

- Обе системы не добавляют вычислительного оверхеда
- Прыжки: только если путь заблокирован (проверка 1 раз в 2 сек)
- Динамические укрытия: просто игнорируют hint-ноды, не пересчитывают
- **FPS импакт: минимальный**

---

## Тестирование

Команда отладки выводит:

```
[JUMP] path blocked at distance 100
[JUMP] npc_combine_s jumping (vel: 150, 200, 500)
[DYNAMIC_COVER] NPC metrocop_1: bypassing static hint-nodes
[DYNAMIC_COVER] NPC metrocop_1: invalidating cover hints
```

---

## История версий

- v1: Фичи 1-3 (Фича 3 не работает - NPCs застревают)
- v2: Фичи 1-2 переделаны (Фича 3 удалена)
- v3: Только Фича 1 (jumping only)
- v4: Фича 1 + Фича 3 с переоценкой (всё равно не работает)
- v5: Фича 1 + Фича 3 обход hint-нодов (работает правильно)
