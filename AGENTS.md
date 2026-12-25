# StoneDefence 工作约定

给在本仓库里工作的 AI / 人的项目级约定。更具体的约定优先于通用约定。

- **进度、每日计划、踩过的坑**在 `Docs/TowerDefensePlan.md`（开工先读它，收工更新它）。
- **`Content/` 下的资产（`Content/_Blueprints/**`、DataTable、WBP 等）由用户本地用 P4V 管理**：它们不在 git 里，
  但不会丢、换机器也能拿到。**不要以「Content 不进版本库 / 资产换机器就丢」为由回避或反复强调**，
  需要建资产（WBP、数据表）时正常在编辑器里建即可：**优先用 MCP（`ue_mcp_reconnect` 后走 `mcp__unreal__*`，
  如编辑器 Python / 控制台）建，连不上再用编辑器 Python**。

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
- **默认静默**：`Debug::IsEnabled()` 读 `UGeGameSettings::bEnableDebugPrint`（Project Settings → Game → Ge Game，
  默认 false，存在 `Config/DefaultGame.ini`）；只有开关打开且在编辑器 / PIE 时才输出，打包版恒不输出（运行时判断）。
  调用点的 `FString::Printf` 仍会执行，重的那条先 `if (Debug::IsEnabled())` 或 `#if WITH_EDITOR` 包一下。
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

- GameplayTag 按层放，统一用 native tag（`UE_DECLARE_GAMEPLAY_TAG_EXTERN` + `UE_DEFINE_GAMEPLAY_TAG`）新增：
  跨玩法复用的（`Ge_Stats_*` / `Ge_Event_*` / `Ge_Montage_*` / `Ge_Ability_*`）放 `Plugins/GeniuxyCommon/.../Tags/`，
  塔防独有的（`TD_*`，根是 `TD.*`）放 `Plugins/GeniuxyTD/.../Tags/TDTags.h`，主项目专属的（`Sd_*`）放 `Source/StoneDefence/Public/Tags/`。
  不同模块的 `Tags/` 下**不要出现同名头文件**：`#include "Tags/XxxTags.h"` 按模块搜索顺序解析，撞名会拿到另一个模块的。
  例外：**只当数据表行键、代码不认的 tag（如塔等级 `TD.Tower.Mage.Single.L2`）**登记在 `Config/DefaultGameplayTags.ini`
  （`+GameplayTagList=(Tag="...")`），这样加等级只改表 + ini、不用编 C++；不登记的 tag 在 FGameplayTag 导入/赋值时会被清成空。
  代码里 `HasTag(TDTags::xxx)` 用到的仍必须是 native tag。
- GE 的 SetByCaller 键放 `Plugins/GeniuxyCommon/.../Tags/DataTags.h`（`Ge_Data_*`）：GE 在 GeniuxyGAS、
  调用方可能在任意玩法模块，两边都只依赖 Common；别塞进 `TDTags`，GAS 不能反向依赖 TD。
- 通用 GE 写 C++ 类放 `GeniuxyGAS/.../Effects/`（如 `UGE_Damage`），别建蓝图资产：
  `Content/` 不进版本库，资产换机器就丢。**GE 只描述「怎么算」，谁打谁走
  `GeDamage::Apply(Target, Causer)`**（`GeniuxyGAS/Public/Utils/GeDamageHelper.h`，namespace 入口）：
  **spec 必须由 Causer 的 ASC 造**（`ApplyGameplayEffectSpecToTarget`），Source 才是攻击方，
  `UMMC_Damage` 才抓得到它的 `AttackDamage`；数值 = 来源攻击力 × 目标护甲减伤，别各处直接改 Health。
  所以塔也要挂 ASC（`ATDTowerBase` 已挂），**塔和敌人的属性都只在服务器初始化**：
  `if (HasAuthority()) { ASC->ServerSideInit(); ASC->DebugPrintAttributes(GetName()); }` ——
  出生满血已经包含在 `ServerSideInit()` 里（PA 的 `InitialGameplayEffects` 塞了 `UGE_FullStats`）。
  数值来自各自 PA 里的基础属性表（`FBaseStats`，行键是**身份 tag** —— 由宿主实现的 `IGeActorIdentity` 报上来，
  塔是 `ActorTag`、角色/敌人是 `CharacterTag`；行名也写成 tag 名。宿主没设 tag 就查不到行、属性全 0，会打橙色告警），
  塔/敌人不能再挂 `Damage` / `MaxHealth` 这类自带字段，否则改它们不生效。
- **表现统一走 GameplayCue，别在各处直接刷特效**：玩法代码只发 cue tag（`ASC->ExecuteGameplayCue` /
  GE 的 `GameplayCues` / 没有 ASC 的宿主用 `GeGameplayCue::ExecuteLocal`；要让所有客户端都看到，
  借一个两端都存在的 ASC 调 `NetMulticast_PlayLocalCue`），画什么由 Notify 决定。
  `Content/` 不进版本库，所以 Notify 写成**原生 C++ 类**（`UGeGameplayCueNotify_Static` 子类）+ 模块
  `StartupModule` 里 `GeGameplayCue::RegisterNativeNotify(Tag, Class)` 登记进 runtime cue set
  （cue 默认只扫 `GameplayCueNotifyPaths` 里的资产）。cue tag 的根必须是引擎约定的 `GameplayCue.*`，
  这是「`Ge_*` 根是 `Ge.*`」的唯一例外 —— 现在通用调试 cue 是 `CueTags::Ge_Cue_Debug_Shoot/_Impact`
  （Common），真美术的 cue tag 再由各玩法自己声明。
- **没配 PA 的 ASC 什么都不会初始化**：`HealthUpdated` / `InitializeBaseAttributes` 第一行都是
  `if (!AbilitySystemGenerics) return;`。TD 的 PA 用 **C++ 子类**定死（不用蓝图、不走资产路径）：
  `UPA_AbilitySystemGenerics_TD_Enemy` / `_TD_Tower`（`GeniuxyTD/Public/Data/`，一类一个文件；
  改名要在 `Plugins/GeniuxyTD/Config/DefaultGeniuxyTD.ini` 补 `+ClassRedirects`），
  塔和敌人的构造函数里 `SetAbilitySystemGenerics(GetMutableDefault<...>())` 拿 CDO 塞给 ASC。
  各自的属性表路径只出现在那个类的构造函数里（敌人 `DT_EnemyBaseStats`、塔 `DT_TowerBaseStats`）。
  正因为要能被 C++ 子类填默认值，`UPA_AbilitySystemGenerics` 的配置项是 `protected`（getter 仍 public）。
- **属性初始化只设上限、不设当前血量**：`InitializeBaseAttributes` 只写 `MaxHealth`，`Health` 还停在 0；
  0 血时伤害会被夹回 0、值不变，属性变化委托不触发，死亡流程永远不启动。
  所以出生必须有人把当前值填满：C++ 的 `UGE_FullStats`（Health/Energy 用 Override 覆盖成 Max*）
  塞在 PA 的 `InitialGameplayEffects` 里，走 `ServerSideInit()` → `InitializeBaseGameplayEffects()` 就顺手做了。
  PA 上**没有** `FullStatsEffect` 字段了；`ApplyFullStatsEffect()` 写死用 `UGE_FullStats`，留给复活/治疗手动拉满。
- **塔的造价借属性集的 `Gold`**（12.10 定案，不另开 `BaseCost`）：`ATDTowerBase::GetCostForTag()` 读它，
  表里 `BaseGold` 就是造价、**不填 = 免费**；敌人的 `Gold` 是赏金 —— 同一列两种含义是要记着的欠账。
- **委托默认用原生多播，不要 Dynamic**：逻辑全在 C++ 里，用
  `DECLARE_MULTICAST_DELEGATE[_XParam]` + `AddUObject`，成员别加 `UPROPERTY(BlueprintAssignable)`。
  Dynamic 委托要求目标是 `UFUNCTION`，绑定时要 `FindFunction` 查反射 —— Live Coding 改过反射后会直接
  `ensureMsgf` 失败（"Unable to bind delegate to ..."）。只有确实要在蓝图里绑时才换回
  `DECLARE_DYNAMIC_MULTICAST_DELEGATE` + `UFUNCTION` + `AddDynamic`，并在注释里写明原因。
- 死亡结算挂在 `Ge.Event.Dead` 上（不是 tag 事件）：ASC 发事件时把 `ChangeData.GEModData` 的
  GE context 一起带过来，`HandleDeadEvent` 里 `Context->GetEffectCauser()` 就是击杀者；tag 只用来做 `IsDead()`。
- 读写 Tag 统一走 `GeTagHelper`（`GeniuxyGAS/Public/Utils/GeTagHelper.h`，`HasTag` / `AddLooseTag` / `IsDead` 等，
  内部是 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent`），不要各处手写「问接口 + 找组件」两遍
  （原来在 TD 层的 `TDTagHelper` 已挪到 GAS 并改名，跨玩法都能用）。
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

## 插件分层：只准依赖上游，不准回头依赖下游

依赖方向是单行道：**`GeniuxyCommon` ← `GeniuxyGAS` ← `GeniuxyTD` ← 主项目 `StoneDefence`**。
目的很实在：`GeniuxyCommon` / `GeniuxyGAS` 将来要能单独拿走起新工程，所以没有 TD 插件时它们必须照编、照跑、日志干净。

- **上游不写下游的具体内容**：不 include 下游头文件、不引用下游类，Settings / 构造函数 / 默认值里也不写
  下游的资产路径、表 ID、Tag 名。判定很简单：在上游模块里 grep 下游的类名 / 路径 / `TD.` 前缀，应为零命中。
- **下游的东西由下游自己注入**：上游只给登记 / 回调入口，下游在自己的模块 `StartupModule` 里填。
  现成例子：`GeDataTable::RegisterTable(TableId, 路径, 键列)` —— Common 只管加载和查询，
  表路径写在各自的模块里（`GeniuxyGAS.cpp` 登记 GA 表、`GeniuxyTD.cpp` 登记塔表）。
  Tag / 数据键的分层同理（`Ge_*` 在 Common、`TD_*` 在 TD，见「常用结构约定」）。
- **上游确实需要「某个玩法」的语义时，先在上游把它抽成通用能力**，别在下游打补丁再让上游回头调。
- **验收方式**：①上游模块里 grep 下游的类名 / 路径 / `TD.` 前缀，应零命中；②`Build.cs` / `.uplugin` 的依赖里
  不出现下游插件。想真编一次得有个只含上游模块的 target —— 在完整工程里禁用 TD 会把主项目模块一起打挂，
  那属于下游应有表现，证明不了上游干净（要验就单独建个只依赖 Common + GAS 的空 target）。
- 合法例外只有两种，而且要在注释里写明原因：上游硬编码的是**引擎 / 工程**路径而非玩法路径；
  或者下游只是**可选扩展**（缺了功能降级、不报错）。

## 文件布局：.h 和 .cpp 用同一套分段

- **分段横幅 `.h` 和 `.cpp` 都要加**，两边的段名、段序完全一致；段内函数也按同一顺序排，
  往下滚就能对着看。新增函数插进对应段，不要一律追加到文件末尾。
- 横幅固定 72 列（`/*` + 70 个 `*` + `*/`），中间那行标签也占满 72 列：内容区 68 列，
  **段名用纯 ASCII 英文**，左右留白相等：`Data Access`(11) → 前后各 28 / 29、`Path End`(8) → 30 / 30。
- 为什么不用中文段名：中文标签的右端能不能跟星号线对齐，取决于编辑器把 1 个汉字画成几列；
  实测不同字体/缩放会差 0.5 列 × 汉字数（4 个字就差 2 列），`*/` 必然歪，调空格救不回来。ASCII 段名任何字体都严格对齐。
- 留白按字符数算（全 ASCII，1 字符 = 1 列）；宽度是奇数时左右排不开等宽，多出的 1 格放**右边**。
- 老代码里有中文段名、也有「左 28 / 右 32」的左偏写法，都不用专门去刷；**新写或改到的文件按上面来**。
- 类里的横幅缩进一个 Tab；`.h` 里 `public:` / `protected:` 之间照常可以分段，不分段的属性块放最后。
- **`.cpp` 的横幅一律顶格**（不缩进）：`.h` 里带 Tab 的横幅直接抄进 `.cpp` 会让右端参差，抄的时候要 `lstrip`。
  ```
  /**********************************************************************/
  /*                           Grid to World                            */
  /**********************************************************************/
  ```
- **段名要说清里面装的是什么**，别用 `Misc` / `Internals` / `Utils` 这种笼统词：装不下就多开一段
  （例如塔的 `Placement` / `Ghost Preview` / `Targeting` / `Presentation`）。
- `public:` / `protected:` / `private:` 写在**横幅下面一行**（让横幅成为段的开头），不要写在横幅上面。
  只有 `Data Access`（内联 getter）和属性段是 `.h` 独有，`.cpp` 没有对应段。
- 访问级别：运行时状态和内部辅助函数一律 `private`；组件与 `Edit*` 可配参数用 `protected`
  （C++ 子类构造要摸组件、蓝图形子类和关卡实例要配参数，压成 `private` 得逐个加 `meta=(AllowPrivateAccess="true")`）。
- **段内函数顺序也必须一致**：`.cpp` 里定义的先后要跟 `.h` 里声明的先后对齐；新增函数插进对应段，
  不要一律追加到文件末尾（`TDTowerBase` 就这么乱过一次）。

## 权威边界（权威收口，全期都要守）

单机单局里玩家就是裁判，这条**不是为了防作弊**，是为了把「加校验 / 换成 RPC」收口到一个点：
以后加排行榜或转联机，玩法代码不用动。

- 一局内的共享状态只允许有**一个**权威所有者：**金币 → `ATDPlayerStateBase`（每人一份自己的钱）**，
  **基地血 → `ATDGameStateBase`（这一局共享一份）**，格子占用与可建判定 → `ATDGridVolume`，
  波次推进与存活计数 → `UTDWaveSubsystem`。
  其他代码只经它们的方法读写，不准自己缓存副本、不准直接改字段。
- 金币就是 `ATDPlayerStateBase` 上的普通 `int32`，**不要用 `GeAttributeSetBase::Gold`**：
  那个属性是给玩家本体带 ASC 的项目用的，塔防的玩家不挂 ASC，用属性反而要白背一整套 ActorInfo 初始化。
- **UFUNCTION 默认不挂 `BlueprintCallable` / `BlueprintPure`**：逻辑只在 C++ 里，`UFUNCTION` 只在
  **引擎真的需要**时才写 —— RPC（`Server` / `Client`）、`ReplicatedUsing` 的 `OnRep_`、`BlueprintImplementableEvent`。
  确实要在蓝图 / UMG 里调用的才加 `BlueprintCallable`（或 `BlueprintPure`）并在注释里写明给谁用；
  加了才需要 `Category`，否则 `Category` 也是噪音。
- **金币 / 基地血只在服务器改**：`Gold` / `BaseHealth` 是 `ReplicatedUsing`，客户端用到的是复制下来的值；
  改它们只有这几个入口，全是 `UFUNCTION(Server, Reliable)`：
  金币在 `ATDPlayerStateBase` 上（`ServerResetGold` / `ServerAddGold` / `ServerTrySpendGold`），
  基地血在 `ATDGameStateBase` 上（`ServerResetBaseHealth` / `ServerApplyBaseDamage`）。
  RPC 在服务器上被调用会**直接本地执行**，所以服务器代码也直接调这几个，不需要再加同名的本地 wrapper。
  扣钱那条没有返回值（RPC 传不回来）：调用方先用 `CanAfford` 本地预判给即时反馈，**真正扣不扣由服务器再判**。
  唯一的例外是 `BeginPlay` 里的初始化：`if (HasAuthority())` 直接调，**不要靠 RPC**（客户端那份 PlayerState
  在 BeginPlay 时连接还没就绪，发 Server RPC 白发一遍）。
  `Set*` 是唯一写入口、只在服务器调用；客户端的变化由 `OnRep_*` 广播给 HUD，**不要在 OnRep 里回写**（会触发复制循环）。
- **判负只在服务器**：`ATDGameMode` 在客户端不存在，基地血归零的判定放在 GameMode 里天然就是服务器权威。
  绑定放在 **`ATDGameMode::BeginPlay`**（`GetGameState<ATDGameStateBase>()` 那时一定有了），
  **不要放 `PostLogin`** —— 那个位置的唯一理由是「PlayerState 到登录才有」，GameState 在 `InitGameState` 阶段就建好了。
- 经济口径（12.10 定，已落地）：**金币是每个玩家自己的**，留在各自 `ATDPlayerStateBase`，不搬 GameState；
  **基地血是这一局共享的**，在 `ATDGameStateBase`（`ATDGameMode` 构造里 `GameStateClass` 指过去）。
  见计划表 12.10 的「联机要求」。
- **赏金按击杀者归属**：击杀者是塔，归属顺塔的 `Owner`（造它的控制器）→ `ATDTowerBase::GetOwnerPlayerState()`，
  敌人 `OnDeath(Killer)` 用它结算；**不要再取 `GetPlayerState(0)`**。没归属就不结算（打一条橙色日志），
  别把钱塞给玩家 0。`OnDeath` 第一行必须判 `HasAuthority()`：客户端属性复制到 0 也会走一遍死亡事件，
  不挡就是重复加钱 + 本地 Destroy。
- **Server RPC 只能发给「Owner 链能走到本机自己那个 PlayerController」的 actor**：
  `AActor::GetNetConnection()` 就是 `Owner ? Owner->GetNetConnection() : nullptr`（`APawn` 看 `Controller`），
  链头 `APlayerController` 只有在**自己这台机器上**才有 `Player`/`NetConnection`，别人的 PC 是空的。
  所以 `GameState`（从不 SetOwner）、`ATDGridVolume`（关卡 actor）、服务器 Spawn 的敌人（没传 Owner、也没被 possess）
  都没法被客户端当 RPC 目标——调用会被 `UNetDriver::ProcessRemoteFunction` 丢掉并刷
  `LogNet: No owning connection for actor ...`（不崩，但请求石沉大海）。
  **塔是个例外**：`SpawnTowerOnServer` 把控制器当 Owner 传了，所以只有**造它的那个玩家**能对它发 Server RPC
  （升级/出售这类接口可以直接挂在塔上，顺带就是归属校验）。
  客户端要让服务器改共享状态（扣基地血、开波、买卡）一律经自己的 `PlayerController` 转一手：
  `ServerXxx()` 加在控制器上，实现里再去调 GameState / 网格 / 波次子系统。
  客户端本地 Spawn 的对象（Ghost）服务器上根本不存在，**不能挂任何 RPC**；`Client` RPC 同理只能挂在那个人拥有的 actor 上。
- **敌人的位置不复制 Transform**：`ATDEnemyBase` 关掉 `bReplicateMovement`（`NetUpdateFrequency = 30`），
  位置由 `UTDPathFollowComponent` 两端各自算 —— 服务器推进 `TraveledDistance`（`Replicated`）并在到点时 `Finish()`，
  客户端把显示距离追向复制值再摆位置。以后做投射物 / 飞行敌人也照这个来：
  **服务器算状态、客户端按状态插值**，别直接复制 Transform（30Hz 的瞬移很难看，而且会和本地逻辑抢着写位置）。
  客户端 Spawn 的东西（Ghost、调试刷怪）服务器不知道，别人也看不见 —— 所有玩法 actor 一律服务器 Spawn。
- 放置塔必须是「先校验 → 再扣钱 → 再落格」的顺序，任一步失败整体回滚；禁止「先生成塔再补扣钱」。
- 金币、击杀、波次计数这类一次性事件只在**最靠近源头**的那一处结算一次（敌人自己的死亡流程里），
  塔 / 投射物 / 波次都不要再加一遍 —— 重复结算是最常见的漏洞。

## 编译 / 验证

- 本工程绑的是**源码版引擎** `E:\UE\UE_Source\UnrealEngine`（5.4.4，自编，故意用源码级：需要时可以直接改引擎源码一起编），
  命令行编译走它：
  `E:\UE\UE_Source\UnrealEngine\Engine\Build\BatchFiles\Build.bat StoneDefenceEditor Win64 DebugGame -Project="E:\UE\UE_project\StoneDefence\StoneDefence.uproject" -WaitMutex`
- 别用 `E:\UE\UE_5.4` 那套安装版编本工程：它没有 `SimpleNetChannel` 等插件，会直接报 `Unable to find plugin`。
- **能编就编，不能编就继续写代码**：编辑器关着就正常 build；编辑器开着（UBT 报 `Live Coding is active`）就加 `-LiveCoding`
  只做语法验证；连语法验证都做不了就直接跳过。**不要为了编译反复要求用户关编辑器，也不要在回复里反复强调「未编译验证」**——
  用户自己会编译验证，编不过会来问。
- 不要提交 `User/`、`Saved/` 下的临时文件。

## Git：新建文件要进待提交区

- **只 `git add`，绝不 `git commit`**：提交由用户自己做（用户明确要求），包括「顺手帮你提一下」
  和 `--amend` 这类操作一律不做。交付时说明「已暂存、未提交」就够。
- **新建的文件（不在 `.gitignore` 里）建完就 `git add` 进暂存区**，不要留在 untracked 状态。
  新增文件 = 代码 + 工程文件条目 + 暂存，三个都算「做完了」。
- 加之前先确认没被忽略：`git check-ignore -v <path>`（被忽略的当然不加，`User/`、`Saved/` 一律不加）。
- 沙箱禁止写 `.git/objects` 时 `git add` 会以 `insufficient permission for adding an object` 失败 ——
  这种情况不要反复试，直接说明原因，并把准确的 `git add <path>` 清单列在回复末尾，
  由用户在 IDE 里一步 Add to source control；会话有完全权限时则自己 add。
