# SL F1 Racing — Windows x64

Полноценный исходный проект аркадно-симуляторной 3D-гонки на C++17 и Raylib.
Включает меню, выбор трёх трасс, обучающий режим, настройки, игрока, пять AI-соперников,
износ/давление шин, визуальные болиды и зрителей.

## Сборка (Windows 10/11, x64)
1. Установите Visual Studio 2022 с компонентом **Desktop development with C++**.
2. Установите CMake 3.20+ и Git.
3. Откройте x64 Native Tools Command Prompt for VS 2022 в папке проекта.
4. Выполните:
   ```bat
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```
5. Запуск: `build\bin\Release\SL_F1_Racing.exe`

CMake автоматически скачивает Raylib 5.5 при первой сборке, поэтому нужен интернет.
Никакие внешние модели или текстуры не требуются: окружение и машины создаются из 3D-примитивов.

## Управление
- W / ↑ — газ
- S / ↓ — тормоз / задний ход
- A,D / ←,→ — поворот
- SPACE — ручной тормоз
- R — вернуть машину на трассу
- ESC — пауза / назад

## Примечание о физике
Это самостоятельная игровая модель, настроенная под управляемую F1-аркаду, а не сертифицированный
телеметрический симулятор конкретного чемпионата. Сцепление, перенос веса, температура,
износ и давление шин влияют на поведение машины. Перегрев и чрезмерное давление могут
вызвать прокол, после которого сцепление резко падает и машину начинает уводить.


## Version 1.1 — handling, graphics and damage
- Added LOW / MEDIUM / HIGH / ULTRA scene-detail presets (track segment density).
- Added volume, FPS counter, fullscreen toggle and camera-distance controls.
- Added component damage: body, front wing, suspension and engine.
- High-speed off-track impacts and contact with rivals can damage the car.
- Engine damage reduces acceleration; suspension damage reduces steering response;
  heavy engine damage can retire the car. Engine damage also adds smoke and wing damage
  changes the front-wing appearance.
- Press R to reset the car and repair it.

Damage is an arcade approximation with visible component states, not a soft-body
deformation solver like BeamNG.drive. The current build still uses procedural primitive
models; matching the reference screenshot pixel-for-pixel would require dedicated
high-detail assets, shaders, and extensive optimization.


### Important build status
This source archive is prepared for CMake + Raylib 5.5. It has not been compiled or run on a Windows machine in this session. The visual damage system is component-based and arcade-style; it does not implement BeamNG.drive's physically deformable soft-body vehicle simulation.


## Version 1.2 — procedural car and circuit visual pass
- Replaced the simple rectangular car body with a layered, smoother procedural open-wheel model:
  tapered nose, sidepods, cockpit, halo, slick tyres, suspension links and front/rear wings.
- Improved track kerbs: red/white strips now sit along both edges of the asphalt instead of spanning the full road.
- This remains a procedural model pass. It is not a photorealistic asset pack and does not yet include
  authored high-poly car meshes, PBR texture maps, ray-traced reflections or BeamNG-style soft-body deformation.


## Version 1.3 — procedural surface and environment pass
- Added runtime-generated asphalt and grass surface textures.
- Added extra grandstand details and increased crowd density.
- Added simple contact-shadow discs under cars and improved sky gradient.
- These are procedural textures and simple scene effects, not scanned photogrammetry,
  physically based material maps, ray-traced reflections or a finished AAA renderer.


## v1.4 — node-based deformation and detachable parts

This update adds an experimental soft-body-style damage layer:
- A 3×3×3 chassis control-node lattice connected by spring constraints.
- Impacts push nearby nodes; the spring network flexes and settles while retaining displacement as a simplified permanent dent.
- Detachable front wing, rear wing and sidepod pieces; detached pieces are independent world objects with gravity, spin and bounce.
- A high-severity impact can also release a wheel-like component.
- The HUD reports soft-body deformation and the number of detached parts.

This is an original lightweight approximation inspired by node/beam vehicle simulation ideas. It is **not** BeamNG.drive's proprietary physics and does not yet deform a continuous high-resolution body mesh. In this version the lattice is a control/physics layer with visible deformation markers, while the car shell is still primarily procedural geometry. Detachment thresholds are game-tuned, not real crash-safety data. Press **R** to reset the car and repair it.


## v1.5 — deformation, debris and race-flow pass
- Chassis control nodes are now sampled by visible shell panels: local dents visibly offset the monocoque, nose and sidepod geometry instead of showing detached markers only.
- Corrected the coordinate-space bug: the lattice stays in car-local space, while detached parts are spawned in world space and keep simulating after the car moves.
- Added breakable left/right mirrors; detached wheels are removed from the corresponding visual wheel slot; debris has independent gravity, spin and bounce.
- Added actual three-lap completion by detecting start/finish-line crossings on the selected closed circuit.
- Results screen now distinguishes a finished race from a retired car.

### Scope and accuracy
This is still a lightweight spring-node approximation, not a high-resolution BeamNG-style soft-body solver. The rendered shell is made from procedural panels whose positions follow nearby control nodes; it is not yet a continuous deformable triangle mesh. Wheel selection for the first detachable wheel is currently a simplified fixed slot. Race circuits remain stylized closed-loop layouts rather than surveyed replicas.

### Build status
The ZIP contains source code and CMake configuration. It has not been compiled or run on Windows in this session. A Windows build workflow is included in `.github/workflows/windows-build.yml`.


## v1.6 — wheel-by-wheel damage and build consistency
- Fixed a C++ declaration/definition mismatch in `DamageModel::Detach` that would prevent the previous source from compiling.
- Split wheel damage into four independent breakable wheel components; an impact can now detach the nearest corner instead of always removing the same wheel.
- Detached wheels are rendered as wheel-like debris and the matching wheel disappears from the car.
- Front/rear wing endplates and supports now disappear together with their wing instead of floating in place.
- Mirrors use their own component IDs, separate from the wheel IDs.
- Debris friction and spin damping were improved so small parts can settle instead of jittering forever.
- HUD counts only currently active detached parts.

### Important limitations
The soft-body lattice is still a low-resolution 3×3×3 spring control cage. Visible body panels follow selected nodes; this is not yet a full deformable triangle mesh. Collision response is simplified and currently approximates impacts from track-edge and rival proximity checks. Detached parts use basic rigid-body gravity, drag and ground bounce; there is no full collision solver between debris, cars and track geometry.

### Build status
Source-only archive. No Windows executable is included, and this version has not been compiled or run in a Windows environment during this turn. Use the included GitHub Actions workflow or CMake instructions to build it.
