# StoneDefence 工作约定

给在本仓库里工作的 AI / 人的项目级约定。更具体的约定优先于通用约定。

## 语言

- 回复、代码注释、日志文案一律用中文。

## 注释：能短就短

- **默认只写一句**，最多三行。只写「代码看不出来的那件事」（为什么这么写、踩过什么坑），
  不写「这行在做什么」。
- 不写教科书式背景（API 原理、引擎内部流程），需要的话放回复里说，不要留在代码里。
- 分点罗列（`- xxx`）超过 3 条就说明写多了，合并成一句话。
- 同一条结论只在**一个**地方写（一般放在实现处），头文件里的声明处一句话带过。

## 调试输出：优先 Debug::Print，尽量不用 UE_LOG

- 统一用 `Debug::Print(...)`（`Plugins/GeniuxyCommon/Source/GeniuxyCommon/Public/Utils/GeDebugHelper.h`）。
  它同时打屏幕（`AddOnScreenDebugMessage`）和日志（内部就是 `UE_LOG(LogTemp, Warning, ...)`），
  PIE / 联机调试时两边都能看到，比裸 `UE_LOG` 更适合调手感和定位。
- **打包版静默**：`WITH_EDITOR == 0` 时整个函数体编译掉（不上屏、不写日志）。
  调试包想保留输出，把 `Debug::bEnableInPackagedBuild` 改成 true 即可；
  调用点的 `FString::Printf` 仍会执行，重的那条自己用 `#if WITH_EDITOR` 包一下。
- 屏幕消息用**键名**，不要手工编号：
  `Debug::Print(TEXT("[GA_Dodge] 激活"), TEXT("Dodge.Activate"), 4.f, FColor::Green);`
  `Debug::Print` 内部有一张静态表（键名 → InKey），同名消息复用同一个 InKey，屏幕上是原地刷新；
  键名第一次出现时从 9000 起顺序分配，不用再维护 `enum` 号段。只有需要固定号段时才用
  `Debug::Print(Msg, InKey, Duration, Color)`。
- 颜色/时长按语义给：警告 = `FColor::Yellow`、流程 = `FColor::Cyan`、成功 = `FColor::Green`、
  被打断 = `FColor::Orange` / `FColor::Red`。
- 只有下列情况才用 `UE_LOG`，并且要写清楚原因：
  - 该模块拿不到 `Utils/GeDebugHelper.h`（例如引擎层 / 不依赖 `GeniuxyCommon` 的模块）；
  - 需要 `Verbose` / `VeryVerbose`、`Error` 等分级，或需要非 `LogTemp` 的自定义日志类别；
  - 高频日志（每帧）——屏幕会刷爆。

## 常用结构约定

- GameplayTag 全部集中在 `Plugins/GeniuxyCommon/.../Tags/`（`StatsTags` / `MontageTags` / `EventTags` / `AbilityTags`），
  用 native tag（`UE_DECLARE_GAMEPLAY_TAG_EXTERN` + `UE_DEFINE_GAMEPLAY_TAG`）新增，不要散落到各模块。
- 动画蒙太奇按 Tag 走 `UCharacterAnimationSet::Montages`（Key 是 Tag）→ `UGeAbilitySystemComponent::MontageMap`，
  能力里用 `GeGameplayAbilityBase::GetMontageByTag()` 查。
- 取蒙太奇**不要**只信 `AreMontagesLoaded()`：它的预加载过滤是 `TSoftObjectPtr::IsValid()`（只有已加载才 true），
  所以标记为 true 不代表这个蒙太奇在内存里。统一写成 `Get()` → 拿不到再 `LoadSynchronous()`。
- 能力激活统一走基类的模板流程，**派生类不要覆盖 `ActivateAbility()`**（基类已 `final`）：
  `ActivateAbility()` = `PrepareActivation()` → `PreLoadMontage()` → `OnActivateAbility()`，
  前两步失败会 `K2_EndAbility()` 并**直接 return**，所以派生类里不用再写 `if (!IsActive()) return;`。
  - 只写自己的激活逻辑 → 覆盖 `OnActivateAbility(...)`；
  - 需要「预加载蒙太奇之前」先准备状态（例如闪避要先算方向，因为蒙太奇按方向取）
    → 覆盖 `PrepareActivation()`，返回 false 表示这次不激活。
- 影响手感的位移优先用 RootMotion / `UAbilityTask_ApplyRootMotionConstantForce`（网络可靠），
  不要直接改 `CharacterMovement->Velocity`。
- 播蒙太奇看不见时，第一嫌疑是 **Slot 名和 AnimGraph 里的 Slot 节点对不上**（montage 会照常跑 notify，
  但没节点接 pose，权重恒为 0）；linked anim layer 里的 Slot 还需要在 layer ABP 上开
  `Use Main Instance Montage Evaluation Data`。

## 编译 / 验证

- 本工程绑的是**源码版引擎** `E:\UE\UE_Source\UnrealEngine`（5.4.4，自编，故意用源码级：需要时可以直接改引擎源码一起编），
  命令行编译走它：
  `E:\UE\UE_Source\UnrealEngine\Engine\Build\BatchFiles\Build.bat StoneDefenceEditor Win64 DebugGame -Project="E:\UE\UE_project\StoneDefence\StoneDefence.uproject" -WaitMutex`
- 别用 `E:\UE\UE_5.4` 那套安装版编本工程：它没有 `SimpleNetChannel` 等插件，会直接报 `Unable to find plugin`。
- **编辑器开着时 UBT 会以「Live Coding is active」拒编**；加 `-LiveCoding` 参数只做语法验证（产出 patch 二进制，不更新可加载的基础 DLL）。
  改类布局（新 UPROPERTY、新虚函数、新类）必须请用户**关掉编辑器**再正常 build，编完用户重开编辑器才生效。
- 沙箱写不进 `Intermediate` / `Binaries` 时编译不了，要明确说明「未编译验证」，并提示用户在 IDE / 命令行里 Build 一次。
- 不要提交 `User/`、`Saved/` 下的临时文件。

## Git：新建文件要进待提交区

- **新建的文件（不在 `.gitignore` 里）建完就 `git add` 进暂存区**，不要留在 untracked 状态。
  新增文件 = 代码 + 工程文件条目 + 暂存，三个都算「做完了」。
- 加之前先确认没被忽略：`git check-ignore -v <path>`（被忽略的当然不加，`User/`、`Saved/` 一律不加）。
- 沙箱禁止写 `.git/objects` 时 `git add` 会以 `insufficient permission for adding an object` 失败 ——
  这种情况不要反复试，直接说明原因，并把准确的 `git add <path>` 清单列在回复末尾，
  由用户在 IDE 里一步 Add to source control；会话有完全权限时则自己 add。
