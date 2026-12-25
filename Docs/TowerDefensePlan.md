# 塔防 Demo 计划表（12.06 – 12.27）

> 12.05 已提前开工（插件 + 基类 + 网格），12.06 – 12.27 正式排期，工作日 2h / 周末 3h，共 **53h**。带 ⚑ 的是「找资源」窗口（合计 3h，不占最后一天）。
> 项目：`E:\UE\UE_project\StoneDefence`
> `完成` 列留了空位，直接打勾或写完成日期。

---

## 一、范围

**必须做（一个能玩通的一局）**

- 灰盒地图 + 样条路径，敌人从入口走到基地
- 3 种塔：单体 / 溅射 / 减速；3 种敌人：小兵 / 快速 / 飞行
- 10 波配置（DataTable），自动出兵、清场进下一波
- 卡牌：手牌 + 费用 + 冷却，点卡 → 放置 → 扣费 → 进冷却
- HUD：金币 / 基地血 / 波次 / 卡牌栏 / 塔详情（升级·出售）
- 胜负结算 + 重开；命中、死亡、炮口反馈

**明确不做**

联机、存档、天赋树、多地图、随机抽卡池、塔升级超过 2 级。

---

## 二、阶段与工时

| 阶段 | 日期 | 天 | 工时 | 产出 |
| --- | --- | --- | --- | --- |
| P0 地基 | 12.05 – 12.08 | 4 | 9h | 网格、路径、俯视相机、能放塔 |
| P1 战斗闭环 | 12.09 – 12.13 | 5 | 12h | 敌人会走会死、三塔能打 |
| P2 波次与卡牌 | 12.14 – 12.18 | 5 | 10h | 10 波自动出、卡牌建塔、HUD 可玩 |
| P3 配置与 AI | 12.19 – 12.22 | 4 | 10h | AI 状态机、全配置化、能赢能输 |
| P4 表现打磨 | 12.23 – 12.25 | 3 | 6h | 美术替换、动画、特效、音效 |
| P5 收尾 | 12.26 – 12.27 | 2 | 6h | 打包 + 演示视频 + 只修 P0 |

## 三、资源与动画（预留 3h）

| 时机 | 找什么 | 去哪 |
| --- | --- | --- |
| ~~12.07（40min）~~ ✅ | ~~3 个塔模型、地面/场景模块、6 张卡牌图标~~ 已完成，见下（6 张卡牌图标实际没入库，12.23 用 FlexibleCombatSystem 技能图标顶上） | — |
| ~~12.23（2h）~~ ✅ | 场景拼图、UI 排版（塔模型已有，不用再找）→ 地面/路/台子材质、卡牌图标已做；场景拼图留给 12.26 | — |
| ~~12.25（30min）~~ ✅ | 5 个音效：放置、攻击、命中、死亡、开波 | 自己用 numpy 合成占位音 + commandlet 导入（没走 freesound / Sonniss），换真音效同名覆盖资产即可 | — |

**已完成（12.07）：塔与怪都从 `E:\UE\UE_project\AssetManager` 拷进 `Content/`**

| 用途 | 资产 | 说明 |
| --- | --- | --- |
| 塔身 | `BattleWizardPBR/Meshes/WizardSM` | **骨骼网格**，`UE4_Mannequin_Skeleton` 骨架，工程里现成的 `Frank_RPG_*` / `MagicalAnimSet` 都能直接喂 |
| 塔武器 | `BattleWizardPBR/Meshes/MagicStaffs/Staff01~03SM` | **静态网格**，正好当 3 种塔的炮管；转 yaw 就是炮塔转头，零动画成本 |
| 敌人 | `ParagonMinions/.../Down_Minions` | `Melee` / `Ranged` / `Siege` / `Super` 四种，各有完整动画（走 / 攻击 / 受击 / 死亡，35–46 条） |

搬资源时踩到/确认的几件事：

- `Dusk_Minions` 自己**没有 Skeleton**，它的网格引用 `Down_Minions/Meshes/Minion_Lane_Core_Skeleton` —— 想用换色皮必须先有 Down_Minions。
  `Melee` / `Ranged` 共用 `Minion_Lane_Core_Skeleton`，`Siege` 是独立的 `Minion_Lane_Siege_Skeleton`。
- 小兵材质只依赖 `ParagonMinions/Characters/Global`（MaterialFunctions / MaterialLayers / ParameterCollections / Eyes），
  这几个少迁一个，敌人就变灰白 Default 材质。本次是整包拷的（33MB + 4.8GB），依赖齐全。
- ParagonMinions 这套是**纯美术**，没有 ABP / BP，动画蓝图得自己做（12.24 那条）。
- **没有飞行小兵**：飞行敌人用工程里现成的 `SuperheroFlight` / `FlightAnim`，或按「落后时砍」第 3 条换加移速的普通兵。
- `Content/` 被 `.gitignore` 忽略，这 4.8GB 不在版本库，**换机器要重迁**。

**已经能省掉的部分（工程里就有，不用找）**

- 塔身骨架：`WizardSM` 是 Mannequin 骨架，工程里的 `MagicalAnimSet` / `Frank_RPG_*` 直接能用（塔其实只要一条 Idle）
- 备选敌人：`Content/UnfCleric`、`Frank_RPG_Sword1`、`ParagonYin` 也能当敌人（英雄/人类模型，观感不如小兵），留作换色或加特殊怪时用
- 血量、护甲、移速、金币属性：`UGeAttributeSetBase` 已自带，不要再写一遍
- **塔不需要动画**：炮塔靠代码转头 + 炮口特效，动画资源整块省掉
- 伤害/减速走 GAS：`UGeAttributeSetBase` + `GE_AttributeModifier`，减速不用自己写计时器

---

## 四、每日计划

> 类名：`Ge` 前缀 = `GeniuxyCommon` 公共基类，`TD` 前缀 = `GeniuxyTD` 插件（可复用层），`Sd` 前缀 = 主项目薄壳。

### P0 地基（12.05 – 12.08，9h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.05 | 六 | 2h | ①GeniuxyTD 插件 + `Ge`/`TD` 两套基类 ②骨架：Grid / Path / Tower / Wave / Card ③`ATDGridVolume` 本体：WorldToCell、占用与可建标记、PIE 网格与鼠标高亮 | 已提前做完 | [✓] ______________ |
| 12.06 | 日 | 3h | ①俯视相机：SpringArm 平移 + 滚轮缩放 ②`ATDPathSpline`：按距离取点、路径可视化 ③灰盒关卡：地面 + 路 + 4 个建造高台 | 路径长度和任意距离的世界坐标能打在屏幕上 | [✓] 12-06 |
| 12.07 | 一 | 2h | ①⚑ 找资源 40min（塔模型/场景/图标先占位）②`ATDTowerBase`：射程、间隔、伤害、`FindTarget()`、炮塔转头 | 占位塔能锁定并转头跟着走过的敌人 | [✓] 12-07 |
| 12.08 | 二 | 2h | ①放置流程：Ghost 预览（半透明、红绿）+ 点击确认 + 占格扣钱 ②非法位置判定：已有塔 / 路径上 / 钱不够 | 能放下 3 个塔，重叠会被拒并给提示 | [✓] 12-07（提前） |

### P1 战斗闭环（12.09 – 12.13，12h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.09 | 三 | 2h | ①`ATDEnemyBase`（继承 TD 的 `ATDCharacterBase`）+ `UTDPathFollowComponent` 沿样条推进，血量/移速/赏金走 `GeAttributeSetBase` ②到终点触发基地扣血 | 生成一个敌人，自己走完全程并扣基地血 | [✓] 12-08（提前，已实测） |
| 12.10 | 四 | 2h | ①伤害统一通道（GE 或直接扣 Health，选一个写死）②死亡：掉金币、销毁、回调波次 | 塔打死敌人 → 金币增加，基地归零能判定失败 | [✓] 12-09（提前，已实测） |
| 12.11 | 五 | 2h | ①塔 A 单体：投掷物类 + 命中结算 ✅ ②索敌策略枚举（先只用"最前"）→ **挪到 12.12** | 单体塔能稳定打死 5 个敌人（已实测） | [✓] 12-11 |
| 12.12 | 六 | 3h | ①塔 B 溅射：球形范围伤害 + 长冷却 ②塔 C 减速：GE 改 MoveSpeed 或挂 `State.Slowed`，2s 衰减 ③炮口闪光、命中特效占位 ④索敌策略枚举：先打"最前"（从 12.11 挪来，`UTDPathFollowComponent::GetProgress()` 已就绪） | 三塔同场，被减速的敌人明显变慢 | [✓] 12-12（B/C 实测通过；③ 改走 GameplayCue，真美术留 12.24） |
| 12.13 | 日 | 3h | ①数值第一轮：塔伤/敌血/金币/波间隔拉到手感能接受 ②`FTDEnemyDef` / `FTDWaveDef` 数据结构 ③填 3 种敌人 + 10 波 | 改表就能改数值，三塔能扛住前 3 波（手动生成） | [✓] 12-13（全做完，数值用户调过；另提前做了 12.14 的波次子系统） |

### P2 波次与卡牌（12.14 – 12.18，10h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.14 | 一 | 2h | ①`UTDWaveSubsystem`（WorldSubsystem）：按波生成、组内间隔、组间延迟、清场进下一波 ②波次状态机：准备/进行/清场/胜利 | 自动从第 1 波跑到第 3 波 | [✓] 12-14（用户实测通过） |
| 12.15 | 二 | 2h | ①`UTDCardDeckComponent`：手牌、费用、冷却、用后进冷却/弃牌 ②卡牌数据表：冷却、对应塔 tag（费用读塔表 BaseGold） | 点卡扣费、卡变灰、冷却能转回来 | [✓] 12-14（提前写完，用户实测通过） |
| 12.16 | 三 | 2h | ①卡牌→建造联动：点卡进放置模式、Esc 退卡、放完扣费 ②费用增长（击杀/时间）+ 钱不够提示 | 全程只用卡牌建塔，不用调试命令 | [✓] 12-15（提前写完，用户实测通过；时间收入默认 5s / +10） |
| 12.17 | 四 | 2h | ①CommonUI HUD：金币、基地血、波次 ②卡牌栏（含冷却遮罩） | HUD 数值与实际一致，卡牌栏能点 | [✓] 12-16（提前完成，用户实测通过；卡牌栏美术编排留 12.23） |
| 12.18 | 五 | 2h | ①塔详情面板：升级·出售 ②鼠标/数字键操作收口 | 纯鼠标+数字键能完整玩一局 | [✓] 12-17（用户实测通过；塔详情面板升级·出售 + 选中/悬停收口） |

### P3 配置与 AI（12.19 – 12.22，10h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.19 | 六 | 3h | ①敌人 AI 状态机：Move → 到点 → 攻击基地/自爆 ②~~飞行敌人走直线不跟样条~~（12.13 已提前做完：`ATDEnemyFlying`）③受击反馈：闪红/硬直 | 两种移动模式都正确，状态切换上屏可见 | [✓] 12-20（僵直改成 `UGE_Stagger` / 闪红挂 `UGE_DamageStagger.GameplayCues`，已收尾） |
| 12.20 | 日 | 3h | ①配置收口：塔等级/敌人/波次/卡牌全走表，缺行报错 ②一张总表看全部数值 ③提前开波奖励 | 只改表就能重配一版数值 | [✓] 12-20（全局数值收进 `UTDGameSettings`、F1 调试总表面板、随时提前开波给金币） |
| 12.21 | 一 | 2h | ①10 波难度曲线 + 基地血/金币产出平衡 ②结算面板 + 重开 | 10 波能跑完，能赢也能输，重开不残留 | [✓] 12-21（结算面板 + 重开完成；10 波难度 / 平衡按现表） |
| 12.22 | 二 | 2h | ①暂停 / 2 倍速 ②基地受击反馈 + 失败流程 | 失败后能完整重来一局 | [✓] 12-22（用户实测通过：F9 暂停 / F2 倍速联网化 + 速度常驻 HUD；基地受击闪红 + 震屏；失败重开沿用 12.21） |

### P4 表现打磨（12.23 – 12.25，6h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.23 | 三 | 2h | ①⚑ 美术替换：塔模型 3 个、地面材质 ②卡牌图标进 HUD | 截图发出去不像灰盒 | [✓] 12-23（塔模型表里已有；新建 `M_TD_Ground`/`M_TD_Road`/`M_TD_Platform` 铺到 Floor·27 路砖·11 台子；卡牌图标 `BindWidget` `CommonLazyImage` 接入；另加选中塔材质射程圈 `M_TD_RangeRing`、`GeGameSettings` 调试开关；PIE 实测项见 12.23 进度） |
| 12.24 | 四 | 2h | ①敌人动画蓝图：走/跑/受击/死亡（复用现有动画包）②特效：炮口、命中、死亡、溅射 | 三种敌人不滑步、不 T-Pose | [✓] 12-24 收尾（① 敌人动画状态机：`UTDEnemyAnimInstance`（基类 `UGeAnimInstanceSimpleBase`，纯 C++ 状态机）+ `DT_Actor_Enemy` 五段动画；② 特效：`GameplayCue.TD.*` 五个 cue（炮口/命中/溅射/死亡/自爆）+ 原生 Notify 播 ParagonMinions 现成粒子，用户 12-25 确认效果可以，见下） |
| 12.25 | 五 | 2h | ①⚑ 音效 30min + 接入 ②手感：命中停顿、轻微震屏、伤害飘字 | 关声音和开声音玩差别明显 | [✓] 12-25 收尾（5 个占位音效 + 接入、伤害飘字、清场顿帧、追踪弹目标死亡乱飞修复、TagHelper 挪 GAS；震屏按决定不做；用户 12-25 实测通过，见下） |

### P5 收尾（12.26 – 12.27，6h）

| 日期 | 周 | 时长 | 任务（做完什么） | 完成标准 | 完成（打勾/写日期） |
| --- | --- | --- | --- | --- | --- |
| 12.26 | 六 | 3h | ①完整通关测 3 局，列 bug 按优先级修 ②打 Development 包并确认能启动 ③场景拼图收尾 | 打包版能玩到结算 | [ ] ______________ |
| 12.27 | 日 | 3h | ①只修 P0（崩/卡死/无法通关），不接新功能 ②录 2–3 分钟演示 + 截图 + 一页说明 ③留 1h 缓冲 | 交付：包 + 视频 + 说明 | [ ] ______________ |

---

## 五、里程碑

- **12.08** — 能放塔
- **12.12** — 三塔齐活，减速塔明显生效
- **12.18** — 纯鼠标完整玩一局
- **12.21** — 10 波跑通，能赢能输，能重开
- **12.25** — 有动画、有特效、有声音 ✅（12-25 实测通过）
- **12.27** — 出包 + 演示视频

## 六、落后时按顺序砍

1. 手牌从固定卡改随机抽卡池 → 直接砍掉
2. 第 3 种塔 → 只做单体 + 溅射
3. 飞行敌人 → 换成普通敌人加移速
4. 伤害飘字 / 震屏 / 音效 → 只留特效
5. 12.23 的美术替换整段推到交付后

**绝不砍**：放置、索敌、波次、胜负、HUD。

## 七、每天收工 3 分钟

- 关键数值用 `Debug::Print` 上屏一条，第二天打开就能看
- 提交一次 git，提交信息写"今天做了什么/卡在哪"
- 没做完的写在第二天第一条，别留在脑子里

---

## 八、交接备忘（每个新会话先读这段）

> 阅读顺序：`AGENTS.md`（工程约定）→ 本节（进度 + 坑）→ 当天的计划行。

### 全期红线：权威收口

> 细则在 `AGENTS.md` 的「权威边界」一节，这里只留每天开工前过一遍的三条。

- 共享状态只有一个权威所有者：金币与基地血 → `ATDPlayerStateBase`，格子占用与可建判定 → `ATDGridVolume`，
  波次推进与存活计数 → `UTDWaveSubsystem`。别处不准存副本、不准直接改字段。
- 放塔 = 先校验 → 再扣钱 → 再落格，任一步失败整体回滚；禁止「先生成塔再补扣钱」。
- 金币 / 击杀 / 波次计数只在最靠源头那处结算一次（敌人自己的死亡流程），塔和投射物不要重复加。

单机里玩家就是裁判，这三条**不是防作弊**——是为了以后加排行榜或转联机时，校验和 RPC 只改一个点。

### 环境与工具

- 源码版引擎 `E:\UE\UE_Source\UnrealEngine`；编译规则见 `AGENTS.md` 的「编译 / 验证」
  （**编辑器开着编不了类布局变更，必须让用户关一次编辑器**）。
- UE 走 MCP：工具名 `mcp__unreal__*`（`editor_run_python` / `editor_get_map_info` / `editor_take_screenshot`）。
- MCP 断线（报 `No command channel open`）时调插件工具 **`ue_mcp_reconnect`**，不用重启 DSH。
  插件源码在 `D:\DSH-plugins\ue-mcp-bridge`（profile 里 `@stonedefence/ue-mcp` 是它的软链），
  不在本工程仓库内；编辑器后启动会自动重连。
- 关卡 `Content/_Blueprints/Maps/TDMap.umap`：走 `TDGameMode`，网格、路径、4 个高台都在里面。
  ⚠️ 整个 `Content/` 被 `.gitignore` 忽略，**关卡不在版本管理里**，改动只存在本地。

### 已完成（12.05 – 12.07）

| 类 / 资产 | 职责 |
| --- | --- |
| `ATDGridVolume` | 世界↔格子换算、`Free/Occupied/Blocked` 状态位、PIE 网格 + 鼠标悬停高亮、路径占格、高台高度查询 `GetSurfaceZ()` |
| `ATDCameraPawn` | WASD 平移 + 滚轮缩放 + 鼠标贴边滚屏；由 `ATDGameMode` 当 DefaultPawn |
| `ATDGameMode` / `ATDPlayerControllerBase` / `ATDPlayerStateBase` | TD 关卡三件套；控制器在 `BeginPlay` 设 `GameAndUI`（鼠标常驻，HUD 可点，键盘仍进游戏） |
| `ATDPathSpline` | 格子摆法 `WaypointCells`（起点→弯→终点）+ 拐角倒角；`GetLocationAtDistance/GetRotationAtDistance/GetPathLength`；`FindFirstInWorld()` 静态入口（推进组件 / 调试假人 / 调试刷怪共用，别再各自写遍历）；PIE 蓝线 + 每 500cm 距离坐标点；路面自动标不可建 |
| `ATDBuildPlatform` | 单格高台，`Grid` + `Cell` + `Height` + `WidthRatio`，自动吸附格子；2×2 跨格已回退（用户明确不要） |
| `ATDTowerBase` / `ATDMageTower` | 塔分两层（`Actors/Tower/`）：父类管 `Root` + `BodyMesh` + `WeaponMesh` + `IdleAnimation`、格子落位、`FindTarget()`（按 `TD.Enemy` Tag 取最近）、整塔 yaw 转头、选中射程圈；子类只把武器挂到 `WeaponSocket`、`BodyMesh` 转 `-90`（坑 #6）。**只存数据不发射**，开火留给 12.11 |
| `ATDPathDebugWalker` | 调试靶子（`Actors/Debug/`）：60cm 方块沿样条匀速走，`bLoop` 用取余回起点（不清零，避免高速时往回跳）；自带一个只装 loose tag 的 ASC，`BeginPlay` 打 `TD.Enemy`；`Path` 留空自动找关卡第一条样条 |
| `TDTags` / `GeTagHelper` | 塔防独有 Tag（根 `TD.*`，现在只有 `TD_Enemy`）+ 读 Tag 收口 `HasTag` / `AddLooseTag`（`GeTagHelper` 后来挪到 `GeniuxyGAS/Public/Utils/GeTagHelper.h` 并改名），取 ASC 走 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent` |
| `ATDPlayerStateBase` 的金币 | 一局内金币的权威所有者：`StartingGold` / `AddGold` / `TrySpendGold` / `CanAfford` + `OnGoldChanged` 委托（HUD 绑它，不轮询）。**普通 `int32`，不用 `GeAttributeSetBase::Gold`**；唯一写入口 `SetGold` 夹非负、变化了才广播。12.08 的「钱不够」直接读它 |
| `ATDPlayerControllerBase` 的放置流程 | `StartTowerPlacement()` → `SpawnActorDeferred` 生成 Ghost（`FinishSpawning` 前就 `SetGhostMode(true)`，否则落地即占格）；`PlayerTick` 跟光标格 + 红绿材质 `MI_BuildGhost_Valid/Invalid`；左键「校验 → `TrySpendGold` → `RegisterOccupation()` → Ghost 转真身」；右键/Esc 取消。数字键 `1/2/3` 是临时入口，12.15 换成卡牌。**12.10 联机化后改成服务器 Spawn，见下面的「联机第 1 步」** |
| TDMap 灰盒 | 模板地板 + 27 块路砖（`Graybox/Road`）+ 4 个台子（`Graybox/Platforms`，200×200×60） |
| `ATDCharacterBase` 的 GAS | 挂 `UGeAbilitySystemComponent` + `UGeAttributeSetBase`；`BeginPlay` 里 `InitAbilityActorInfo(this, this)` 后调虚函数 `InitializeAttributes()`。取 ASC 统一走 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent`（内部先 Cast `IAbilitySystemInterface`，拿不到再 `FindComponentByClass` 兜底），所以**不实现 `IAbilitySystemInterface`**。**不走 `ServerSideInit`**：那条要配 PA 数据资产 |
| `UTDPathFollowComponent` | 自己累计走过的距离，按距离取 `ATDPathSpline` 的位置/朝向摆属主；速度只读属主的 `MoveSpeed` 属性（减速 GE 下一帧就生效）；Z 自动抬半个胶囊高；到终点广播 `OnPathFinished` |
| `ATDEnemyBase` | 继承 `ATDCharacterBase`，`BeginPlay` 打 `TD.Enemy` loose tag + 绑 `OnPathFinished`；血量/移速/赏金写进属性集（赏金放 `Gold` 属性，只是「这只怪值多少钱」）；到终点 `ApplyBaseDamage` 后销毁；自带圆柱占位体，蓝图配了骨骼网格就自动隐藏 |
| `ATDPlayerStateBase` 的基地血 | 与金币同级的权威：`MaxBaseHealth` / `BaseHealth` / `ApplyBaseDamage` / `ResetBaseHealth` + `OnBaseHealthChanged`，唯一写入口 `SetBaseHealth` 夹 [0, Max]；默认 20 血 |
| 数字键 `4` | 调试刷怪：路径起点生成一个敌人（`DebugEnemyClass` 留空就直接 Spawn C++ 的 `ATDEnemyBase`）。12.14 波次接管后删 |

`ATDGridVolume` 12.07 补了两个放置流程要用的接口：`GetCellUnderCursor()`（原 `GetHoveredCell` 改公开 + 改名）、
`GetCellBuildLocation(Cell)`（格中心，Z 已抬到台面高度）。

### 踩过的坑（别再踩）

1. **PIE 不重跑 `OnConstruction`**：需要运行期生效的初始化（如高台登记自己）必须放 `BeginPlay`，否则编辑器里正常、PIE 里失效。
2. `USplineComponent` 的编辑器白线**不做深度测试**，永远盖在几何体上——别拿它判断路径高低，要看得看 PIE 里画的调试线。
3. 高台尺寸只由 `Height` / `WidthRatio` 决定，**不要动 Actor 缩放**（会和 Mesh 缩放相乘）。
4. 「塔只能建在台子上」是查 `ATDGridVolume::Platforms`（`HasPlatformAt`）实现的，**没有**加 `Platform` 状态位：
   状态位会被 `RebuildCellStates()` 重置成 `Free`，多一份数据就多一处会失配。
   判定统一收在 `ATDGridVolume::CanBuildAt(Cell, &Reason)` 一处（越界 / 路面 / 已占 / 没台子），
   悬停高亮和放置流程都调它，别在控制器里再拼一遍。开关是 `bRequirePlatformToBuild`。
5. 路径高度是「网格平面 + `PathHeightOffset`」，**不认识高台**；要让路径避让高台需要单独做。
6. **Mannequin 系网格自身朝 +Y，而 Actor 前向是 +X**：`BodyMesh` 必须相对转 `-90` yaw 才正对目标
   （UE 第三人称模板也是这么设的）。忘了这步的表现是「塔确实在跟目标，但脸朝旁边」，不是索敌失败。
   `ATDMageTower` 构造里已经焊死了，换别的骨骼网格时先确认朝向。
7. `WizardSM` 上加了一个自定义插槽 `WeaponSocket`（不是 `hand_r`），法杖挂这儿才能握对位置。
8. **基类构造函数带 `FObjectInitializer` 时，UHT 的派生类也必须带**：`ATDCharacterBase(const FObjectInitializer&)` 之后
   写 `ATDEnemyBase()` 会报 `C2512: no appropriate default constructor available`，得写成
   `ATDEnemyBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)`。
9. 控制器里别用 `SpawnLocation` 当局部变量名：`APlayerController` 自己有这个成员，MSVC 按 `/W4 + 警告当错误` 直接拦（C4458）。
10. **塔 / NPC 的能力必须是 `NetExecutionPolicy = ServerOnly`**。没有 PlayerController 的宿主，`AbilityActorInfo->IsLocallyControlled()`
      会落到 `IsNetAuthority()`（看 `ActorInfo->OwnerActor` 的 role）；而引擎默认的 `LocalPredicted` 在
      `HasNetworkAuthorityToActivateTriggeredAbility` 里只看「本地控制」，判假就**静默丢掉事件触发**
      （`HandleGameplayEvent` 返回 0、没有任何日志，`CanActivateAbility` 根本不会被调用）。12.11 的「塔打不出子弹」就是这个。
11. 能力统一用 `InstancedPerActor`（已写进 `UGeGameplayAbilityBase` 构造）：非实例化时 `bIsActive` 挂在 **CDO** 上，
    只要有一次激活漏调 `EndAbility`，同类能力在所有宿主上一起变哑，而且没有任何日志。
12. `UDataTable` **没有** `IsDataValid`（不像 `UPrimaryDataAsset`），行结构只有 `OnPostDataImport` / `OnDataTableChanged`
    两个回调、而且拿到的是 const 表——改不了行名。所以 GA 配置表的校验只能做成：`InitializeAbilityData` 里一次性审计
    （缺表 / 行名不对 / 没填 AbilityClass）+ 控制台 `Ge.NormalizeAbilityDefRows` 一键把行名改成能力类名。
    行名 = 能力类名是 `FindAbilityDef` 走 O(1) 的前提，写错只会退回扫表，不会查不到。
13. **非 ASCII 文件名不能放在子目录里**：在 VS 里编译会直接崩（`MSB3073`，UBT 退出码 `-532462766`）。
    UBT 的 adaptive unity 拿 `git status` 输出来算工作集，而 git 会把中文路径写成 `"Docs/\345\241..."`（八进制转义 + 引号）；
    `GitSourceFileWorkingSet.AddPath` 不还原转义，把 `\` 当目录分隔符，于是 `Docs/` 后面紧跟 `\345` 被当成「连续分隔符」，
    `FileReference.Combine` 抛异常。**在仓库根目录不炸**（没有 `/`，只是记一个垃圾路径），一挪进子目录就必崩。
    所以文档一律 ASCII 文件名（本计划表因此叫 `Docs/TowerDefensePlan.md`），中文放正文。
14. **Server RPC 只能发给「Owner 链能走到本机自己那个 PlayerController」的 actor**（细则在 AGENTS「权威边界」）：
    `AActor::GetNetConnection()` 就是 `Owner ? Owner->GetNetConnection() : nullptr`（`APawn` 看 `Controller`），
    所以 **GameState / 关卡里的 `ATDGridVolume` / 服务器 Spawn 的敌人** 都不能当 RPC 目标 —— 调用会被
    `ProcessRemoteFunction` 丢掉并刷 `LogNet: No owning connection for actor ...`（不崩，但请求石沉大海）。
    客户端要改共享状态一律经自己的控制器转一手（`HandleDebugDamageBase` → `ServerDebugDamageBase` 就是这条）；
    塔是例外：`SpawnTowerOnServer` 把控制器当 Owner 传了，所以升级/出售这类接口可以直接挂在塔上（顺带就是归属校验）。

15. **MCP 报 `Remote node is not available` ≠ 编辑器没开，是组播绑定地址不匹配**：UE 的 Python 远程执行默认只监听
    `127.0.0.1:6766`（`PythonScriptPluginSettings.RemoteExecutionMulticastBindAddress`，默认 `127.0.0.1`），
    而 `@runreal/unreal-mcp` 的客户端**硬编码**用 `0.0.0.0` 加入组播 → 两边不在同一个接口上，永远发现不到节点；
    这时 `ue_mcp_reconnect` 也没用（重挂出来的进程同样发现不了）。
    改客户端一个字符串即可：`D:\Tools\npm-cache\_npx\<hash>\node_modules\@runreal\unreal-mcp\dist\index.js` 里
    `new RemoteExecutionConfig(1, ["239.0.0.1", 6766], "0.0.0.0")` → `"127.0.0.1"`，然后 `ue_mcp_reconnect`。
    （「正路」是把编辑器的 Multicast Bind Address 改成 `0.0.0.0`，但那等于让局域网能执行 python，不推荐。）
    排查手法：直接 `node dist/bin.js` 看到 `Could not find a node`，再用同一个库分别以 `0.0.0.0` / `127.0.0.1`
    各试一次 `getFirstRemoteNode` —— 后者能找到节点就确诊。npx 缓存一旦重建，这处补丁要重新打。

16. **ListView 的 `EntryWidgetClass` 想填 C++ 类（原生 UUserWidget 子类）**：`UListViewBase::RebuildWidget()` 的
    `#if WITH_EDITOR` 校验看 `EntryWidgetClass->ClassGeneratedBy` 是不是 `UBlueprint`、`!bCooked`，原生 C++ 类的
    `ClassGeneratedBy` 恒空 → 不管构造函数 / setter / `meta=(EntryClass=)` 怎么指定，都会整列表换成报错文字
    「EntryWidgetClass [...] is not a Blueprint class」（`EntryClass` / `EntryInterface` 这两个 meta 只喂细节面板的
    类选择器过滤，运行时只认 `EntryWidgetClass` 属性；打包版 `WITH_EDITOR=0` 没这段校验）。
    → 绕法：指定前写一句 `Entry::StaticClass()->bCooked = true;`（`bCooked` 是 `UClass` 公有字段）跳过校验，
    纯 C++ 条目在 PIE 里就能正常生成；`UTDWidgetCardList` 构造函数里已经这么干（`#if WITH_EDITOR` 包着）。
    做 WBP 子类条目后那几行可删。
    **另外 `EntryClass` 元数据写错位置也不生效**：写在 `BindWidget` 属性（如 `CardList` 的 UPROPERTY meta）上时，
    引擎 `FDynamicEntryWidgetDetailsBase::AddEntryClassPicker` 要先 `WidgetInstance.GetTypedOuter<UUserWidget>()`
    拿到「拥有它的 UUserWidget 实例」再去比 BindWidget 属性指针；WBP 设计师里选中的是模板树控件，外层是
    `WidgetTree` → `WidgetBlueprint` 资产，没有 UUserWidget 实例，属性上的 meta 根本读不到 → 选择器不过滤。
    写 `UCLASS(meta = (EntryClass = "/Script/GeniuxyTD.TDWidgetCardEntry"))`（放在列表类 `UTDWidgetCardList` 上，
    走「遍历控件类及其父类的 UCLASS 元数据」那条回退）才会在设计器里生效（已是现在的写法；UCLASS 元数据改动
    Live Coding 不刷新，要重启编辑器才看得到选择器过滤）。

17. **联机别顺别人的 `Owner` 控制器拿 `PlayerState`**：`PlayerState` 在所有端都存在（`APlayerState` 是
    `bAlwaysRelevant`，`GameState->PlayerArray` 里也有全部玩家）；但 `AController` 构造函数设了
    `bOnlyRelevantToOwner = true`，**别人的 `PlayerController` 不会复制到你的客户端，你本机只有自己的
    `PlayerController`**。所以「塔的 Owner = 造它的控制器 → `GetOwnerPlayerState()`」这条链只在本人端和服务器上通，
    别人客户端上 `GetOwner()` 解析成空，升级按钮就会提示「这座塔没有归属玩家」。
    要跨端认归属就把 `PlayerState` 指针存成复制属性（`ATDTowerBase::OwnerPlayerState`），别存控制器。

### 12.08 进度（12.07 提前做掉大半）

C++ 侧全写完了，**只差 PIE 里实测一遍**。

- ✅ Ghost 预览：`ATDPlayerControllerBase::StartTowerPlacement()` → `SpawnActorDeferred` 生成塔的 Ghost
  （`FinishSpawning` 之前就 `SetGhostMode(true)`，否则它一落地就占格）。
- ✅ 可建性上色：直接换 `/Game/_Blueprints/Materials/` 里的 `MI_BuildGhost_Valid` / `MI_BuildGhost_Invalid`
  （父材质 `M_BuildGhost`，两个实例只覆写 `TintColor` + `Opacity`，不用投机参数）。
- ✅ 点击确认：校验 → `TrySpendGold` → `RegisterOccupation()` → Ghost 转真身（不重新 Spawn，不闪）。
  顺序就是「权威边界」那条，扣钱失败原地不动。
- ✅ 非法判定四种，各有打屏：网格外 / 路面上 / 已有塔 / 金币不够。
- ✅ 取消：右键或 Esc 销毁 Ghost，把网格自带的悬停高亮还回去。
- ✅ 调试入口：数字键 `1/2/3`。`DebugTowerClasses` 没配时，**自动拿关卡里已经摆好的那座塔**
  当类和装配模板（`CopyVisualAssemblyFrom`）——因为现在的塔是把 `WizardSM` 配在关卡实例上的，
  类默认值是空的，直接用类的 Spawn 会得到一个隐形 Ghost。
- ✅ PIE 实测通过：按 `1` 进放置模式 → 绿/红跟着光标 → 放下 3 个塔 → 重叠 / 路面 / 金币不够都能被拒并给提示。

**补充规则：塔只能建在 `ATDBuildPlatform` 上**（`bRequirePlatformToBuild`，默认开）。
判定统一在 `ATDGridVolume::CanBuildAt(Cell, &Reason)`，悬停高亮和放置流程共用，见坑 #4。

12.15 卡牌做好后，`StartTowerPlacement` 由卡牌调，数字键这条临时入口可以删。

### 12.09 进度（12.08 提前一天做完，已实测）

编译通过 + 用户 review / 实测都过了。

- ✅ `ATDCharacterBase` 变成真会 GAS 的根：ASC + `UGeAttributeSetBase`；
  属性装配走 `InitAbilityActorInfo(this, this)` + 子类重写 `InitializeAttributes()`，**没走 `ServerSideInit`**（那条要 PA 数据资产）。
- ✅ 取 ASC 只用一条路：`UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent`（内部先 Cast 接口、再 `FindComponentByClass` 兜底），
  所以**刻意不实现 `IAbilitySystemInterface`**；`ATDPathDebugWalker` 的接口也一并去掉了。
- ✅ `UTDPathFollowComponent`：累计距离 → `GetLocationAtDistance` 摆位置，速度只读属主 `MoveSpeed` 属性；
  Z 自动按胶囊半高抬（样条画在地面上，角色原点在胶囊中心）。
- ✅ `ATDEnemyBase`：`TD.Enemy` loose tag（塔的 `FindTarget` 立刻能锁它）、圆柱占位体、到终点扣基地血后销毁。
- ✅ `ATDPlayerStateBase` 基地血（默认 20，`ApplyBaseDamage(1)` 一次一点），与金币同一套写法。
- ✅ 数字键 `4` 刷怪，不需要配任何资产。

**怎么验**（下次回归照这个来）：进 `TDMap` → 按 `4` → 屏幕上 `[Enemy] … 血量 100/100 · 移速 300 · 赏金 10`
（这是**属性集回读值**，全 0 就说明 ASC 没接上）→ 圆柱沿路走到头 → `[Enemy] 到达终点，基地 -1` + `[Base] 基地血 19 / 20`。

**12.10 开工前先注意**：`UGeAbilitySystemComponent::HealthUpdated` 第一行就是 `if (!AbilitySystemGenerics …) return;`，
我们没配 PA，所以 **Health 归零不会自动挂 `Ge_Stats.Health_Empty` / 发 `Ge_Event.Dead`**。
12.10 的死亡判定要么在自己的伤害入口里判 `GetHealth() <= 0`，要么绕过 ASC 直接绑属性变化委托，别指望那套自动流程。

已知留到后面：敌人之间没有间距控制（同一帧多只从起点出生会叠一起，12.14 靠波次间隔错开）；
减速、溅射都还没接（12.12）；敌人还没有蓝图子类，12.13 填数据表时一起建。

### 12.10 进度（12.08 做，12.09 PIE 实测通过）

- ✅ **伤害统一通道**：入口是 `GeDamage::Apply(Target, Causer)`
  （`GeniuxyGAS/Public/Utils/GeDamageHelper.h`，和 `GeTagHelper` / `Debug` 一样的 namespace 写法）。
  放 Utils 而不是 `UGE_Damage` 的静态方法：GE 只描述「伤害怎么算」，谁打谁属于玩法层。
  spec 由 **Causer 的 ASC** 造、再 `ApplyGameplayEffectSpecToTarget` 打到目标身上，这样
  Source 捕获才是攻击方、Target 捕获才是受害者；`UMMC_Damage` 抓两边：
  `来源 AttackDamage × (1 - 0.06*Armor/(1+0.06*|Armor|))`，返回负数（GE 对 Health 做加法）。
  所以**塔也挂了 ASC**（`ATDTowerBase`：ASC + 属性集，`BeginPlay` 把 `Damage` 写进 `AttackDamage`）。
  踩过的坑：spec 在受害者身上 `MakeOutgoingSpec` 时 Source 等于受害者自己，AttackDamage 恒 0，伤害静默为 0。
  GE 放 GAS 而不是 TD：它不是塔防独有的；用 C++ 类不用蓝图资产：`Content/` 不进版本库，资产换机器就丢。
- ✅ 塔里直接调（`ATDTowerBase::TryFire` → `GeDamage::Apply(Target, this)`），
  入口自己挡「任一方没 ASC / 目标已挂 `Ge.Stats.Dead`」，尸体不会重复挨打。
- ✅ **属性初始化统一到服务器、走 ASC**：PA 用 **C++ 子类**定死，一类一个文件、不用建资产：
  `UPA_AbilitySystemGenerics_TD_Enemy`（`Public/Data/PA_AbilitySystemGenerics_TD_Enemy.h`，表 `DT_EnemyBaseStats`）
  / `UPA_AbilitySystemGenerics_TD_Tower`（`..._TD_Tower.h`，表 `DT_TowerBaseStats`）；塔和敌人构造函数里
  `SetAbilitySystemGenerics(GetMutableDefault<...>())` 把 CDO 塞给 ASC。
  （类名改过一次，旧的 `..._Enemy` / `..._Tower` 在 `Plugins/GeniuxyTD/Config/DefaultGeniuxyTD.ini` 里配了 `+ClassRedirects`。）
  （`UPA_AbilitySystemGenerics` 的配置项因此从 private 改成 protected，getter 仍然 public。）
  `BeginPlay` 里 `if (HasAuthority()) { ASC->ServerSideInit(); ASC->DebugPrintAttributes(GetName()); }`。
  **踩到的坑**：`InitializeBaseAttributes` 只写 `MaxHealth`，`Health` 停在 0 —— 0 血时伤害被夹回 0、值不变、
  委托不触发，死亡流程永远不启动。所以出生必须把当前值填满，最终做法是：
  **C++ 的 `UGE_FullStats` 塞进 PA 的 `InitialGameplayEffects`**，由 `ServerSideInit()` →
  `InitializeBaseGameplayEffects()` 顺手执行（PA 上原来的 `FullStatsEffect` 字段已删；
  `ApplyFullStatsEffect()` 现在写死用 `UGE_FullStats`，留给以后复活/治疗手动拉满）。
  `UGE_FullStats` 放在 `GeniuxyGAS/Public/Effects/Modifier/Core/`（TD 的 PA 要 include 它，所以在 Public）。
  两张表都用行结构 `FBaseStats`，当初按 `ActorClass` 精确匹配类，表里没行就是全 0
  （⚠ 12.12 已改成身份 tag 匹配、`ActorClass` 列删掉了，见第十节）。
  塔和敌人自带的 `Damage` / `MaxHealth` / `MoveSpeed` / `Bounty` 字段已删，别再往回加；
  塔的 `Cost` 也删了，改成读属性集里的 `Gold`（见上面「12.10 待办」）。
- ✅ **死亡走事件 + GE context**：血量归零 → ASC 的 `HealthUpdated` 挂 `Ge.Stats.Dead`（`UGE_Stats_Death`）
  并发 `Ge.Event.Dead`，事件里带 `ChangeData.GEModData->EffectSpec` 的 context →
  `ATDCharacterBase::HandleDeadEvent` 里 `Context->GetEffectCauser()` 取出**击杀者** → `OnDeath(Killer)`。
  tag 只用来做 `IsDead()` 状态判断。**没 PA 时 `HealthUpdated` 第一行就早退**，死亡 tag 和事件都不会出现。
- ✅ `ATDEnemyBase::OnDeath(Killer)` 是**唯一击杀结算点**：`AddGold(赏金)` + `NotifyEnemyRemoved` + 打屏（带击杀者）+ `Destroy()`。
  走到终点（`HandlePathFinished`）同样 `NotifyEnemyRemoved`，否则波次永远清不了场。
- ✅ `UTDWaveSubsystem` 加存活计数（`NotifyEnemySpawned` / `NotifyEnemyRemoved` / `GetAliveCount`），
  波次状态机仍是 12.14 的活。
- ✅ `ATDGameMode` 在 `PostLogin` 绑基地血委托 → 归零置 `bGameOver` 并打屏；`PostLogin` 才拿得到 PlayerState，放 `BeginPlay` 会拿不到。
- ✅ 调试键：`5` 扣基地血 5（验判负，刷 20 只怪走完太慢）；原来的「打敌人 25」删了 —— 伤害现在要求来源有 ASC，塔自己会开火就够了。
- ✅ `ATDTowerBase::TryFire` **临时直伤**（冷却到点直接扣目标血），12.11 做投掷物时整段删掉。

**怎么验**（12.09 实测通过，日志对得上）：进 `TDMap` → 按 `1` 在台子上放塔 → 按 `4` 刷怪
→ 屏幕依次出现
`[GAS] BP_Tower_Mage_C_0 血 100/100 · 蓝 0/0 · 移速 0 · 攻击 25`（属性表生效）
`[GAS] TDEnemyBase_0 血 100/100 · 蓝 0/0 · 移速 300 · 攻击 0`
`[Damage] … 血量 100 → 75 → 50 → 25`（塔攻击力 25、护甲 0）
`[Economy] 金币 +50`（表里 `BaseGold`）+ `[Wave] … 离场 · 存活 0` + `[Enemy] … 被 BP_Tower_Mage_C_0 击杀，赏金 +50`
→ 按 `5` 四次把基地打到 0 → `[Game] 基地被摧毁`，再按 `4` 提示「本局已结束，不再刷怪」。

**12.09 收尾清理**（只动今天写的代码）：
- `ATDEnemyBase` 里「玩家 0 PlayerState」和「离场通知」原来在两处（到终点 / 死亡）各抄一遍，
  收成 `GetTDPlayerState()` / `NotifyWaveRemoved()` 两个小工具，放在 `Settlement` 段。
- `ATDPlayerStateBase::BeginPlay` 的双重权威判断去掉（`Reset*` 内部已经判了）。
- 确认 `TDEnemyBase.cpp` 已无 `UGeAttributeSetBase` 的残留 include（随 `InitializeAttributes` 一起删掉了）。

已知小尾巴：**致死后 `[Damage] … 血量 25 → 0` 会排在击杀日志后面**，因为它是 apply 返回后才打的，不是顺序错了。
`TDPathDebugWalker` 调试假人 ✅ 12.09 已从 `TDMap` 删掉；`GeDamage::Apply` 现在也会拒绝没有属性集的目标。

注意：这次新增了 UCLASS / 若干 UFUNCTION（反射布局变了），Live Coding 虽然编过，但 PIE 里如果行为诡异就重启一次编辑器。

**12.09 联机修正（双人 PIE 时发现的）**：`Gold` / `BaseHealth` 原来是普通 `int32`、**没有复制**，
客户端按 `5` 扣基地血只改本地副本 → 服务器不知道 → `GameMode` 判不了负（而且 GameMode 只在服务器存在）。已改：

- 两个字段改成 `ReplicatedUsing = OnRep_*`，`GetLifetimeReplicatedProps` 里 `DOREPLIFETIME`；
  客户端靠 `OnRep_*` 广播给 HUD（**不在 OnRep 里回写**，否则复制循环）。
- 写入口全部收成 Server RPC：`ServerResetGold` / `ServerAddGold` / `ServerTrySpendGold` /
  `ServerResetBaseHealth` / `ServerApplyBaseDamage`，`Set*` 仍是唯一写入口、只在服务器调用。
  服务器代码也直接调这几个（RPC 在服务器上会本地执行），不再留同名的本地 wrapper。
- `TrySpendGold` 没有返回值可用（RPC 传不回来）：放置流程先用 `CanAfford` 本地预判，**真正扣不扣由服务器再判**。
- `BeginPlay` 里 `if (HasAuthority())` 直接调 `ServerReset*`，不走 RPC（客户端那份此时连接还没就绪）。

⚠ 口径已定（12.10）：**金币不搬**，就留在各自的 PlayerState（每人一份自己的钱）；
**只有基地血搬 GameState**（这一局共享）。见下面「联机要求」。

### 12.10 进度（12.10 做）：射程 / 攻速搬进属性集

- ✅ `FBaseStats` 加 `BaseAttackRange` / `BaseAttackInterval` / `BaseTurnSpeed`，属性集加三个属性
  （含复制 + OnRep），`InitializeBaseAttributes` 里赋值；塔侧删掉那三个 `EditAnywhere` 字段，
  改读 `GetAttackRange()` / `GetAttackInterval()` / `GetTurnSpeed()`。
  ⚠ `DT_TowerBaseStats` 是在加列之前存的，这三列现在全是 **0**，而三种 0 的表现完全不同：
  射程 0 = 永不索敌、转头 0 = 永不转头、间隔 0 会被 `Max(..., 0.01)` 夹成每秒 100 发。
  必须打开表给塔行填上（600 / 1.0 / 360）。
- ✅ `Cost` 定案：**继续借属性集里的 `Gold`**，不加 `BaseCost`、不单开 TD 属性集。
  同一列 `BaseGold` 在敌人行是赏金、在塔行是造价，这个欠账先记着。
  ⚠ 塔那行 `BaseGold` 忘了填 = 造价 0 = **免费建塔**。

### 12.10 联机第 1 步：塔改服务器 Spawn（12.10 做）

- ✅ 塔 `bReplicates = true` + `PlacementCell` 走 `DOREPLIFETIME` 复制。
- ✅ 放置收口成 `ServerRequestPlaceTower(TowerClass, Cell)`：服务器 `CanBuildAt` → `CanAfford` → 扣钱 →
  `SpawnTowerOnServer()`（生成失败把钱退回去）。客户端只剩 Ghost，点确认后销毁，塔靠复制回来。
- ✅ 造价改成 `ATDTowerBase::GetCostOfClass()`（实例方法）：读 `DT_TowerBaseStats` 里 `GetClass()` 匹配那行的 `BaseGold`，
  **不再读 ASC**（客户端的属性要等服务器 `ServerSideInit` 之后再复制，之前读恒 0，等于客户端永远"钱够"）。
  实塔还没生成时（放置预判、服务端 RPC）用 CDO 问造价：`TowerClass->GetDefaultObject<ATDTowerBase>()->GetCostOfClass()`。
  ⚠ 判等要用 `GetClass()` 不是 `StaticClass()`：表里的行填的是蓝图类，拿父类去比永远是 0。
- ✅ **网格 / 待机动画靠塔类默认值**：它们本身不在复制范围内，但**蓝图类的默认值两边都有**，
  所以服务器 Spawn 的塔复制到客户端自然带网格。为「装配配在关卡实例上」写的
  `CopyVisualAssemblyFrom` / `AdoptVisualFromPlacedTower` / `FindPlacedTower` 已全删（12.10 关卡里那座参照塔也删了）。
  ⚠ 由此得出一条硬约定：**塔的网格必须配在塔类（蓝图）上**，配到关卡实例上的话，联机时客户端看到的就是隐形塔。
- 客户端格位占用没有单独复制：靠引擎「初始属性先于 BeginPlay」的保证，客户端塔自己 `RegisterOccupation()`
  + 首次 Tick `SnapToCell`。真出问题再改 `ReplicatedUsing = OnRep_PlacementCell`。
- ✋ 第 1 步还没收尾的：赏金归属塔的 owner（第 4 步）。敌人只在服务器 Spawn 已在第 3 步做掉。

### 12.10 联机第 2 步：基地血搬 GameState（12.10 做）

- ✅ 新建 `AGeGameStateBase : AGameState`（GeniuxyCommon，公共根）+ `ATDGameStateBase`（带基地血）；
  `ATDGameMode` 构造里 `GameStateClass = ATDGameStateBase::StaticClass()`。
  ⚠ 必须派生 `AGameState`：`AGeGameModeBase` 是 `AGameMode`，和 `AGameStateBase` 混用引擎会直接报不兼容。
- ✅ 基地血搬到 `ATDGameStateBase`（`ServerResetBaseHealth` / `ServerApplyBaseDamage` / `OnBaseHealthChanged`），
  `ATDPlayerStateBase` 只留金币。
- ✅ 判负的委托改到 `ATDGameMode::BeginPlay` 里绑 `GetGameState<ATDGameStateBase>()->OnBaseHealthChanged`，
  `PostLogin` 覆盖删掉 —— GameState 在 `InitGameState` 阶段就建好了，比任何登录都早。
- ✅ 调用点已全部改到 GameState：`ATDEnemyBase::HandlePathFinished`、原来的调试键 `5`（已整段删除）。
- ⚠ `HandlePathFinished` 里的早退要小心：`if (!HasAuthority()) return;` 是对的（客户端也会 tick 路径跟随、会走到终点），
  但「拿不到 GameState 就 return」会让怪**既不销毁也不通知波次** → 波次永远清不了场，还不报错。
  只让扣血那句做判空，销毁/通知照跑。

### 12.10 联机第 3 步：敌人只在服务器 Spawn + 路径推进收口（12.10 做）

- ✅ 调试刷怪改走 `ServerSpawnDebugEnemy`（控制器上的 Server RPC），敌人只在服务器 Spawn。
- ✅ 推进只在服务器：`UTDPathFollowComponent` 的 `TraveledDistance` 改成 `Replicated`（组件 `SetIsReplicatedByDefault(true)`）；
  服务器 `AdvanceOnServer()` 推进距离并在到终点时 `Finish()`，客户端 `InterpolateOnClient()` 把显示距离追向复制值
  （追赶速度 = `max(MoveSpeed, FallbackSpeed) × 1.5`），再按这个距离摆位置。
- ✅ 敌人 `SetReplicatingMovement(false)` + `NetUpdateFrequency = 30`：**位置只有一个来源**，
  不让 CMC / 引擎再把 Transform 复制一遍跟你抢（`AActor::ReplicatedMovement` 受 `IsReplicatingMovement()` 控制）。
- ✅ `HandlePathFinished` 回到「只在服务器」：客户端不再本地 `Destroy()`、也不再通知波次，基地血自然只扣一次。
- ⚠ 客户端第一帧的位置靠 `BeginPlay` 里 `ApplyTransform(0, true, ClientDistance)` 吸到路径上，
  **不依赖出生 Transform 复制**（`bReplicateMovement = false` 之后本来也不保证）。
- 想调手感只有三处：`InterpolateOnClient` 的 1.5 倍追赶、`NetUpdateFrequency`、以及服务器自己的 `MoveSpeed`。

### 12.10 联机第 4 步：赏金按击杀者归属（12.10 做）

- ✅ 塔的归属**不另存字段**，顺 `Owner` 取：`SpawnTowerOnServer` 里把控制器当 Owner 传了，
  `ATDTowerBase::GetOwnerPlayerState()` = `Cast<AController>(GetOwner())->GetPlayerState<ATDPlayerStateBase>()`。
  少一份会漂的副本，控制器换了归属也自动跟着变。
- ✅ `ATDEnemyBase::ResolveKillerPlayerState(Killer)`：击杀者是塔 → 塔的归属玩家；是 Pawn → 它的 Controller；
  都不匹配（自爆 / 环境伤害 / 击杀者已退出）→ 返回 null。
- ✅ `OnDeath` 第一行补 `if (!HasAuthority()) return;`：客户端的属性复制到 0 也会走一遍死亡事件，
  不挡就是**重复加钱 + 本地 Destroy**（以前没暴露是因为服务器先 Destroy、客户端常常收不到 0 血）。
- ✅ 无归属时打一条橙色日志「无归属，未结算」，不再把钱塞给玩家 0。
- ✅ 顺带删掉 `ATDEnemyBase::GetTDPlayerState()` —— 塔防里最后一处 `GetPlayerState(this, 0)` 没了。
- 下一步想接的话：塔的升级 / 出售接口可以直接挂在塔上，`Owner` 链天然只让主人调（见 AGENTS 的 Server RPC 那节）。

### 12.10 收工

**做完**
- 联机四步全齐：塔服务器 Spawn / 基地血搬 GameState / 敌人服务器 Spawn + 推进收口 / 赏金按击杀者归属。
- 射程 · 攻速 · 转头都进了属性集：塔读 `AttackRange` / `AttackInterval` / `TurnSpeed`，
  敌人转身也读 `TurnSpeed`（表里没填时退 `FallbackTurnSpeed = 540`）。
- 资产侧确认过（读 uasset 里的数值）：塔行 `BaseMaxHealth 100` / `BaseAttackDamage 25` /
  `BaseAttackRange 600` / `BaseAttackInterval 1` / `BaseTurnSpeed 360` 都填了。

**明天第一条（12.11）**
- 塔 A 单体：投掷物类 + 命中结算，删掉 `ATDTowerBase::TryFire` 里的**临时直伤**（现在冷却到点直接扣血）。
- 索敌策略枚举（先只用「最前」，`UTDPathFollowComponent::GetProgress()` 已经留好）。

**收尾清理**
- `SetGhostMode(bool)` 收成 `EnterGhostMode()`：真塔由服务器 Spawn，Ghost 用完直接销毁，没有「转回真身」这条路；
  连带删掉原材质备份（`SavedBodyMaterials` / `SavedWeaponMaterials`）那套已经用不到的逻辑。

### 12.10 追加要求：要能联机（12.09 记，12.10 定口径）

**目标：一个人能跑通，两个人（房主 Listen Server + 1 个客户端）也要能一起玩。**
12.10 定的经济口径：**金币是每个人自己的钱**（留在各自 PlayerState，不搬），
**基地血是这一局共享的**（搬 GameState）。今天要的验收很低也很硬：
**一台机器造出来的塔、服务器打的怪，另一方都得看得见、还能接着玩**（不要求两人同时造塔不冲突）。

- **权威在服务器**：金币 / 基地血 / 格子占用 / 波次推进 / 击杀结算都只在服务器改，客户端只读。
  现有结构已经是这个形状（`ATDPlayerStateBase` / `ATDGridVolume` / `UTDWaveSubsystem`），改造时别往客户端加写入。
- **伤害与死亡只在服务器**：`GeDamage::Apply` 的调用点必须在服务器（塔开火、投射物命中都判在服务器）。
- **塔放置走 Server RPC**：客户端只画 Ghost，校验 → 扣钱 → Spawn 真塔全在服务器，客户端靠复制看见。
  现在是「Ghost 直接转真身」，联机下要改成服务器 Spawn + 客户端销毁 Ghost。
- **金币每人一份（不搬）**：扣的是**发起请求那个玩家**的 PlayerState；
  赏金归**击杀者的塔的归属玩家**，所以塔在服务器 Spawn 时要记住 `OwnerPlayerState`，
  `ATDEnemyBase::OnDeath(Killer)` 顺着 Killer 找到塔再找到玩家。
- **基地血搬 GameState**：新建 `ATDGameState`（`AGameStateBase` 派生，它自带复制），
  `BaseHealth` / `MaxBaseHealth` + 两个 Server RPC；敌人到终点扣它，`ATDGameMode` 绑它判负。
- **塔要复制**：`ATDTowerBase` 是 AActor（`bReplicates` 默认 **false**），必须自己开；
  `PlacementCell` 一起复制（`OnRep_` 里吸附），`RegisterOccupation` 只在服务器执行。
- **格子占用要复制**：客户端 Ghost 的红绿读的是同一个 `ATDGridVolume`，
  所以格子状态要复制（`TArray<uint8>` + `OnRep` 重建），否则客户端看到的永远是空地。
- **敌人已经在复制，但推进逻辑要收口**：`ACharacter`（`APawn`）默认 `bReplicates = true`，问题在两处：
  ①调试键 `4` 是**客户端本地 Spawn**，得改成服务器；②`UTDPathFollowComponent` 两端都 tick，
  客户端的 `Finish()` 也会发一次扣血 → **基地血扣两次**。做法：路径推进只在服务器跑、客户端不 Finish，
  位置靠复制；嫌 30Hz 瞬移难看就把「已走距离」当复制值、客户端自己插值摆位置，别直接复制 Transform。
- **别用 `UGameplayStatics::GetPlayerState(this, 0)`**：目前 3 处（敌人到终点、敌人死亡掉钱、调试键）。
  基地血改 GameState、赏金改击杀者归属之后，这几处都能消掉。
- 调试键只在服务器生效，不算联机路径。

### 12.11 进度（单体子弹 + GA 冷却数据驱动，已实测通过）

**做完**

- ✅ **子弹分两层**：Common `AGeProjectileBase` 只管「飞 + 撞 + 生命周期」——方向/速度复制、服务器每帧沿位移扫一个球
  （`SweepMultiByObjectType(ECC_Pawn)`，比 Overlap 稳）、`HitActors` 去重、四个虚钩子
  `CanHit` / `ShouldStopOnHit` / `UpdateDirection` / `HandleHit`；TD `ATDProjectileBase` 只加「只打 `TD.Enemy`」、
  「追指定目标」、「`bHitOthersOnTheWay` 途中也打路人」。**三种子弹 = 三种配置**（带目标只打目标 / 带目标也打路人 / 不带目标直线飞）。
  完全穿透弹（目标也穿）按计划留到以后。
- ✅ **`GA_Shoot`**：`Ge.Event.Shoot` 触发 → `MakeOutgoingGameplayEffectSpec(UGE_Damage)`（spec 必须由**射手自己的 ASC** 造）
  → `SpawnActorDeferred` 出膛点生成 → `InitProjectile` → `FinishSpawning`。子弹类优先取 GA 配置表的
  `FGeAbilityDef::ProjectileClass`（塔填 `ATDProjectileBase`），没配就用 GA 上的默认值。
- ✅ **冷却 / 消耗数据驱动**：`DT_AbilityDefs`（行结构 `FGeAbilityDef`：`AbilityClass` / `CooldownTags` / `CooldownTime` /
  `CostValue` / `ProjectileClass`）+ `UGeGasSubsystem`（`UEngineSubsystem`，在 `ATDGameStateBase::BeginPlay` 里显式
  `InitializeAbilityData()`，两端都调）+ `UGeGasDeveloperSettings`（Project Settings → Game → Ge Data）。
  **一个 `UGE_Cooldown_Base` 服务所有能力**：时长走 `SetByCaller(Ge.Data.SetByCaller.Cooldown)`，
  冷却标签在 `ApplyCooldown` 里作为 `DynamicGrantedTags` 打上去（GE 类上不挂标签，否则能力之间互相拦）。
  冷却数值优先级：表 `CooldownTime` → 属主 `AttackInterval`（塔的攻速）→ 0（夹 1s 下限并报警）。
- ✅ **`GA_Shoot` 的实例化/网络策略**：`InstancedPerActor`（已上提到 `UGeGameplayAbilityBase` 构造）+
  **`NetExecutionPolicy = ServerOnly`**（本次的真因，见坑 #10）。
- ✅ 消耗 GE 拆成 `UGE_Cost_Base`（抽象，只负责「瞬时 + 修饰器怎么配」）+ `UGE_Cost_Energy`（扣 Energy）。
  **目前未接线**：塔开火不花资源，第一个要花蓝的能力在构造函数里设 `CostGameplayEffectClass` 即可，
  数值仍从配置表 `CostValue` 来，扣哪个属性由 CostGE 的 Additive 修饰器决定。
- ✅ 新增标签：`Ge.Data.SetByCaller.Cooldown` / `.Cost`、`Ge.Cooldown`（兜底）+ `Ge.Cooldown.Shoot`（表里用）。

**试过并回退的（别再往回加）**

- 塔上加 `AttackAbilityClass`、每帧问 ASC「冷却还剩几秒」来减少无效事件：省下的只是事件派发，多了一个状态面，
  而且「每秒问一次 ASC」和原来的问题一样。**开火间隔只存在 CooldownGE 一处**，塔里不存副本。
- `GE_Cooldown_Shoot`（一个能力一个冷却 GE）：被「一个 GE 类 + 动态授予标签」取代，删了。

**现状与欠账**

- 塔的伤害走「GA 造 spec → 子弹带着 spec → 命中 `ApplyGameplayEffectSpecToTarget`」，
  `GeDamage::Apply` 目前**没有调用点**，留给非 GA 来源（环境 / 自爆 / 调试）用。
- 子弹占位是引擎球（`/Engine/BasicShapes/Sphere`）+ 红色调试球（`bDrawDebugShot`，换真美术时关掉）；
  出膛点走法杖网格的炮口插槽（`ATDTowerBase::MuzzleSocket`，默认 `Muzzle`，找不到就退回法杖网格位置）。
  真子弹和炮口特效都在 12.12 / 12.24 一起处理。
- 索敌仍是「射程内最近」，**「先打最前」挪到 12.12**。

**怎么验**（下次回归照这个来）：进 `TDMap` → `1` 放塔 → `4` 刷怪 → 屏幕出现 `[Tower] 锁定 TDEnemyBase_0（567 cm）`
→ 塔每 1 秒打一发（15cm 占位小球飞向目标）→ `[Enemy] … 被 BP_Tower_Mage_C_0 击杀，赏金 +50` + `[Economy] 金币 +…`
→ 敌人走不到终点。把 `DT_TowerBaseStats` 塔行的 `BaseAttackInterval` 改成 `0.3`，出弹频率立刻变快（不用改代码），
这就是「表 → 冷却」的验收。
⚠ 12.11 收尾时调试日志清掉了：想看逐发伤害 / 冷却就在
`UGeAttributeSetBase::PostGameplayEffectExecute`（扣血）和 `UGeGameplayAbilityBase::ApplyCooldown`（冷却秒数）
各临时加一条 `Debug::Print`，看完删掉。

### 12.12 进度（塔表接管装配：外观 / 能力 / 开火事件都归 `DT_Actor_Tower`）

**做完**

- ✅ **身份 tag 上提到 Common**：`AGeActorBase::ActorTag` + `IGeActorIdentity::GetIdentityTag()`（角色侧是
  `AGeCharacterBase::CharacterTag`）。属性表、塔表都按它认行，`ASC` 不再自己存一份 tag（`InitializeBaseAttributes`
  直接问 owner）。`ActorTag` 是 `Replicated`：塔的 tag 由生成方在 Spawn 时按表定，客户端必须拿到同一个才能查同一行
  （网格这类资产本来就不复制，只能两端各自套）。
- ✅ **塔的装配从「蓝图里配」改成「表里配」**：`FTDTowerDef` 加了 `TowerClass` / `BodyMesh` / `WeaponMesh` /
  `BodyMaterial` / `IdleAnimation` / `BasicGATags`，旧单值 `AttackEventTag` → `AttackAbilitiesEventTags`（容器，一塔可多能力）。
  ⚠ 12.10 那条「塔的网格必须配在塔类（蓝图）上」在塔这里作废：客户端在 `BeginPlay` 按 tag 自己套表，不再依赖类默认值。
- ✅ **`ApplyTowerDef` 从 BeginPlay 挪到生成阶段**：入口是 `SetupFromTowerDef(TowerTag)`，生成方在 `FinishSpawning` 之前调。
  三条理由：① Ghost 的幽灵材质必须在套表**之后**盖，否则 `SetSkeletalMesh` / `SetMaterial` 会把它刷掉（原顺序下是真 bug）；
  ② 套表要早于 GAS 初始化 —— 属性表按身份 tag 认行，tag 晚一步就是全 0 属性（0 血 / 免费塔）；
  ③ 顺序从「靠注释提醒记得先 SetActorTag」变成结构性保证（Spawn 必然早于 BeginPlay）。
  `BeginPlay` 只留 `if (!bTowerDefApplied) ApplyTowerDef();` 兜底：客户端复制来的塔、关卡里手摆的塔都走它；
  `ApplyTowerDef` 自己幂等（`GiveAbility` 不去重，重复排进 `BasicAbilities` 会让同一发事件打两遍）。
- ✅ **能力授予收口到塔表**：`BasicGATags`（`Ge.Ability.Shoot.Single` / `.Splash` / `.Slow`）→ `DT_AbilityDefs` 的
  `AbilityClass` → `ASC->AddBasicAbility()` → `ServerSideInit` 里统一授予。**PA 不再授予任何能力，塔的 ASC 也不用再手填 `BasicAbilities`**。
- ✅ **GA 上不再硬编码身份**：`AbilityDefTag` / `TriggerEventTag` 从 `GA_Shoot*` 构造函数里全删，`DT_AbilityDefs` 是唯一真源；
  GA 在 `PostInitProperties` / `PostLoad` 按**类**反查自己那一行（`GeAbilityDefs::FindByClass`）；CDO 是模块加载时建的、
  那时表还没加载，所以 ASC 在 `GiveAbility` **之前**再刷一遍（`SyncAbilityTriggersBeforeGrant`）——
  引擎只在授予时按 `AbilityTriggers` 建「事件 → 能力」映射，授予之后再补只能去改 ASC 内部 map，没必要。

**踩到的坑**

- `TriggerFireEventTags` 改成容器时把默认值掏空了：表里漏配就是「站着不开火、且没有日志」。构造函数里补回
  `Ge.Event.Shoot` 兜底（旧代码那条「AttackEventTag 没配」的告警随之删掉，靠默认值兜住）。
- `TowerTag`（表里的行键列）和 `ActorTag`（Actor 身上的身份 tag）是两个东西：改名的旧注释误导过一轮，注释已对齐。

**顺带清掉的**

- `FBaseStats::ActorClass` 删了（行键只剩 `ActorTag`）：塔 / 英雄 / 敌人都走身份 tag，`Config/DefaultGame.ini` 里
  `KeyProperty` 也改成 `ActorTag`（这样整理行名的工具能把行名刷成 tag 名）。新增敌人身份 tag
  `TD.Enemy.Minion` / `.Fast` / `.Flying`，C++ 敌人类默认用 `.Minion`。
- `InitializeBaseAttributes` 找不到属性行时现在会打橙色告警（以前是静默 `return`，表现为 0 血 / 免费塔还查不出原因）。
- **③ 炮口闪光 / 命中特效占位 → 改走 GameplayCue**（项目要求表现统一走 cue）：
  `GeniuxyGAS/.../Cues/GeGameplayCueNotify_Static`（原生 Notify 基类，现在画球占位）+ `Cues/GeGameplayCue_Debug`
  （`UGeGameplayCue_DebugShoot` / `_DebugImpact` 两个具体表现）+ `Utils/GeGameplayCueHelper`
  （`RegisterNativeNotify` 把原生类登记进 runtime cue set、`ExecuteLocal` 本地播）。
  cue tag 是通用的、放 Common：`Ge_Cue_Debug_Shoot` / `.Impact`（`GameplayCue.Ge.Debug.*`），
  登记在 `GeniuxyGAS::StartupModule` —— 塔防只是「用」这两个调试 cue，12.24 换真美术时加自己的 `GameplayCue.TD.*`。
  播放点：子弹 `BeginPlay` 发炮口 cue（两端各播，位置来自复制的初始 Transform）、
  命中/溅射发命中 cue（溅射半径走 `RawMagnitude`，同一个 Notify 画出范围圈）。
  **命中要两端都看到**：命中只在服务器判定，所以借**被打中那个敌人的 ASC** 广播一次
  （`UGeAbilitySystemComponent::NetMulticast_PlayLocalCue`，服务器调用时本地也播）；借敌人而不是子弹，
  是因为子弹命中后当帧就 `Destroy()`，RPC 有丢失风险。没 ASC 的目标（调试假人）退回 `ExecuteLocal` 本地播。

**怎么验**：进 `TDMap` → `1` 放塔 → Ghost 应该是**半透明的**（不是实心塔）→ 放下后塔有网格、1 秒打一发 → `4` 刷怪能被打死。
第二步能过，就说明「套表早于 Ghost 材质、早于 GAS 初始化」这两条都对了。

### 12.12 收工

**做完**
- 塔 B 溅射 / 塔 C 减速 / 索敌「最前」跑通（用户实测）；炮口与命中表现改走 GameplayCue（原生 Notify，零蓝图资产）。
- 塔表接管装配：`DT_Actor_Tower` 一行定死装配 + 打法，塔类只剩一个身份 tag；属性表行键统一成身份 tag
  （`FBaseStats::ActorClass` 删了，`DT_HeroBaseStats` 也在编辑器里迁完）。
- 身份 tag 全部可复制（`ActorTag` / `CharacterTag`）：客户端靠自己那份 tag 查同一行、自己套外观。

**收尾清理（当天写的东西里的冗余）**
- 溅射命中原来会播两次 cue（基类小命中球 + 子类范围圈）→ 改成虚函数 `GetImpactCueMagnitude()`：
  一次 `PlayImpactCue`，半径由子类给，`PlayImpactCue` 也收回 `private`。
- `FGameplayCueParameters` 的拼装原来在 3 处各抄一遍 → 收成 `GeGameplayCue::MakeParams(Causer, Location, Magnitude, Normal)`。
- 删掉 `GeAbilitySystemComponent.h` 里一段没有挂在任何成员上的悬空注释。
- **刻意没动的**：`AGeProjectileBase::bDrawDebugShot`（每帧红线 + 命中球）留着 —— 子弹占位球只有 15cm，
  没有这条线根本看不见飞行轨迹；真要清场再关它，不是冗余。

**明天第一条（12.13）**
- 数值第一轮：塔伤 / 敌血 / 金币 / 波间隔拉到手感能接受。
- `FTDEnemyDef` / `FTDWaveDef` 数据结构 + 填 3 种敌人（`TD.Enemy.Minion/Fast/Flying` tag 和敌人类默认值已就位）+ 10 波。

### 12.13 进度（数据结构 + 三型敌人 + 10 波，一次填完）

**代码**（新增文件，已暂存）
- `Types/TDEnemyDef.h`：`FTDEnemyDef`（`EnemyTag` 行键 + `EnemyClass` + `DisplayName`），**一个软引用都没有**——
  数值 / 行为不搬进来：血量 / 移速 / 赏金仍在 `DT_EnemyBaseStats`，到终点扣几点血仍在类上，避免两处真源。
- `Types/TDWaveDef.h`：`FTDSpawnGroup`（`EnemyTag` / `Count` / `SpawnInterval` 组内间隔 / `DelayBeforeGroup` 组间延迟）
  + `FTDWaveDef`（`WaveIndex` + `SpawnGroups`）。**顺序只认 `WaveIndex`**：行名按字符串排是 1、10、2，
  所以波次表登记时没有键列（`NAME_None`），行名随便写（现填 `Wave_01`…）。
- 查表入口：`TDEnemyDefs::Find(EnemyTag)`、`TDWaveDefs::FindByIndex(WaveIndex)`（十几行的表直接扫，不维护索引）。
- 两张表在 `GeniuxyTD::StartupModule` 登记：`EnemyDefs` → `/Game/_Blueprints/Data/ActorDefs/DT_Actor_Enemy`（键列 `EnemyTag`）、
  `WaveDefs` → `/Game/_Blueprints/Data/Wave/DT_Wave`（无键列）。

**资产**（Content 不进版本库，换机器要重填）
- 敌人分型一度用过蓝图子类（只改 `CharacterTag`），**12.13 晚些改成「出兵时按表写 tag」后全删了**：
  `DT_Actor_Enemy` 的 `EnemyTag` 就是真源，`ATDEnemyBase` 一个类能顶三型，只有飞行要单独的类（走法不同）。
  和塔一个思路（塔的 tag 也是生成方按表写进 Actor），**不要再回到「一型一个类 / 一个蓝图」**。
- `DT_Actor_Enemy` 3 行、`DT_EnemyBaseStats` 3 行、`DT_Wave` 10 行，都已在编辑器里存盘。

数值第一版（**12.13 当天已由用户再调过一轮，以表为准**；下面是当时填的初始值，只作对照）：
塔单发 25／0.5s、溅射 20／1.5s、减速 10／0.5s；起始金币 1000、基地血 20。

| 敌人 | 血 | 移速 | 赏金 |
| --- | --- | --- | --- |
| Minion | 500 | 300 | 50 |
| Fast | 300 | 450 | 35 |
| Flying | 400 | 300 | 60 |

10 波节奏：1–2 波纯小兵 5 / 7 只；3 波起加快兵、5 波起加飞行兵；组内间隔 1.2s → 0.6s、组间延迟 4s → 2s；
第 10 波 16 + 10 + 8。

**欠账（12.13 收工时仍留着的）**
- `FTDWaveDef` 已接上（见下面的收工小节）；波号重复 / 缺号还没有专门的检查，`FindNext` 只能容忍缺号。
- ~~三种敌人都没配骨骼网格（场上还是占位圆柱）~~ → 12.18 后补里已给 `FTDEnemyDef` 加 `BodyMesh` / `BodyMaterial` /
  `MoveAnimation`，重启编辑器后在 `DT_Actor_Enemy` 里配；状态机 / 混合动画仍留 12.24。
- 想单独试快速 / 飞行：把 `BP_PlayerController_TD` 的 `DebugEnemyTag` 改成 `TD.Enemy.Fast` / `.Flying` 再按 `4`
  （`DebugEnemyClass` 已删，类从 `DT_Actor_Enemy` 查）。

### 12.13 追加：波次子系统接上 `FTDWaveDef` + 敌人类归位

**文件布局**
- `Characters/Enemies/`：`TDEnemyBase` 挪进来；新增 `ATDEnemyFlying`。**分型不靠类**：出兵时 `SetCharacterTag(Def->EnemyTag)`
  （Deferred 生成、早于 `BeginPlay` 的 GAS 初始化），所以快速敌人直接共用 `ATDEnemyBase`，
  之前那两个临时蓝图 `BP_TDEnemy_Fast` / `_Flying` 已删。
- `ATDEnemyFlying` 真的会飞：不跟样条，出生点 → 路径终点直线飞；`TraveledDistance` 复制 + 客户端插值，
  和 `UTDPathFollowComponent` 一个套路（不复制 Transform）。`FlyHeight` 默认 250。
  它在构造函数里仍把 tag 默认成 `TD.Enemy.Flying`，手摆进关卡也不会查错行。
- 数字键 `6`：立刻开下一波（控制器 Server RPC 转一手）；12.20 的「提前开波」直接复用这个入口。
- 调试刷怪（数字键 4）加了 `DebugEnemyTag`：留空用类的默认 tag，填 `TD.Enemy.Fast` 就能直接试快速兵，
  不用为它建类。

**`UTDWaveSubsystem`（12.14 的内容提前落地）**
- 自动开第一波（`FirstWaveDelay` 5s）→ 按 `SpawnGroups` 出兵（组内 `SpawnInterval`、组间 `DelayBeforeGroup`）→
  出完转 `Clearing` → 存活归零算过 → 波间 5s 自动下一波 → `FindNext` 没有下一波就 `Victory`。
- 状态枚举 `ETDWaveState`（Idle / Spawning / Clearing / Victory）+ 一个 `OnWaveChanged(ETDWaveState)` 给 HUD；
  `GetTotalWaveCount()` 就是表行数。
- **只在服务器跑**：`IsServerSide()` 判 NetMode，另外 `DoesSupportWorldType` 挡掉编辑器世界 ——
  WorldSubsystem 默认连 Editor 世界都建，不挡就会在编辑器里自动出兵。
- 出兵时先看 `ATDGameMode::IsGameOver()`：基地没了就别再刷。
- 踩的坑：**手动开波必须清掉 `WaveTimer`**，否则「自动开下一波」的定时器照旧触发 → 连开两波。

### 12.13 收工

**做完**
- 数据结构：`FTDEnemyDef`（tag + 类）/ `FTDWaveDef`（波号 + 出怪组）+ `TDEnemyDefs::Find` /
  `TDWaveDefs::FindByIndex`·`FindNext`·`GetWaveCount`；两张表在 `GeniuxyTD::StartupModule` 登记。
- 波次子系统（12.14 的内容提前落地）+ 敌人类归位 `Characters/Enemies/` + `ATDEnemyFlying` 直线飞。
- 数字键 `6` 立刻开下一波；数字键 `4` 调试刷怪改成「按 tag 出一只」。
- 数值第一轮：用户自己调完（表里）。

**当天代码的收尾清理（有冗余，已收）**
- **生成路径写了两遍**（子系统 / 控制器各一份「找起点 → Deferred → 写 tag → FinishSpawning → 记存活」）→
  收成公开的 `UTDWaveSubsystem::SpawnEnemyOnServer(EnemyTag)`，控制器只发 RPC + 打屏；
  顺带删掉 `DebugEnemyClass`（类从表的 `EnemyTag` 查，别留第二个入口）。
- **委托 3 → 1**：`OnWaveStarted` / `OnWaveCleared` / `OnAllWavesCleared` 合成 `OnWaveChanged(ETDWaveState)` ——
  想知道「开始 / 清完 / 胜利」看枚举就够了，三个事件是同一件事的三种切法。
- **`FTDEnemyDef::DisplayName` 保留**（用户定）：当行备注 / 以后的敌人名（HUD、伤害飘字会读它）。
  目前没有代码读它 —— 知道这一点就行，别以为改了它会有什么效果。
- **刻意没合并的**：`ATDEnemyFlying` 里「服务器推进距离 / 客户端插值 / 摆位置」和 `UTDPathFollowComponent`
  是同一套路的第二份实现（约 20 行）。合并要给组件加「直线段」模式和两套位置映射，还要额外支持飞行高度，
  反而更绕；等出现第三种「直线移动」的宿主再抽成基类。注释里已点明同源。

**明天第一条（12.15）**
- `UTDCardDeckComponent`：手牌 / 费用 / 冷却 / 弃牌 + 卡牌数据资产（费用、冷却、塔 tag）。
- 卡牌进放置模式直接调 `ATDPlayerControllerBase::StartTowerPlacement(TowerTag)`，
  数字键 `1/2/3` 那条临时入口可以删。

**下次开编辑器第一件事**
- 这轮删了 `DebugEnemyClass` 属性（反射变更，Live Coding 不生效）：重启后确认 `BP_PlayerController_TD` 里
  只剩 `DebugEnemyTag`，没有残留配置要清。

### 12.15 进度（卡牌组件 + 卡表，已编译通过，待 PIE 验证）

12.15 的内容在 12.14 提前写完。定案：**卡表不写费用**（造价读 `DT_TowerBaseStats` 的 `BaseGold`）、
卡牌另起 `TD.Card.*` tag、冷却**服务器权威 + 复制**、数字键 `1/2/3` 直接「用卡」测组件。

**代码**
- `Types/TDCardDef.h/.cpp`：`FTDCardDef`（`CardTag` 行键 / `TowerTag` / `CooldownSeconds` / `DisplayName` / `Icon`）
  + `TDCardDefs::Find`；表登记在 `GeniuxyTD::StartupModule`：`/Game/_Blueprints/Data/Card/DT_Card`，键列 `CardTag`。
- `TDTags` 新增 3 个卡牌 tag：`TD.Card.Mage.Single` / `.Splash` / `.Slow`（`TD_Card_Mage_*`）。
- `UTDCardDeckComponent`（控制器构造函数里 `CreateDefaultSubobject`，蓝图自带）：
  - 手牌固定 3 张：`HandCards`（默认三座塔各一张，蓝图可改）；不做抽卡池 / 弃牌堆。
  - 查询：`GetHand` / `GetTowerTag` / `GetCost` / `IsCardReady` / `CanUseCard` / `GetCooldownRemaining`；
    `CanUseCard` 给中文原因（「冷却中 3.2s」/「金币不够（需要 …，现有 …）」），12.16 提示和 12.17 置灰共用。
  - 使用：`RequestUseCard(HandIndex)` → `ServerUseCard`（Server RPC）→ 再校验 → `ServerTrySpendGold` → 起冷却；
    `BeginCooldownOnServer(CardTag)` 给 12.16 用（放置流程已经扣过钱，这里只起冷却，别再扣）。
  - 冷却：`Cooldowns` 数组复制（`FTDCardCooldown` 的 `Remaining` + `UseSerial`）；客户端 `OnRep_Cooldowns` 按 `UseSerial`
    认「新的一次冷却」并本地倒数，`TickComponent` 到点清掉并广播原生多播 `OnDeckChanged`；Tick 平时关着，有冷却才开。
- 控制器：数字键 `1/2/3` 改成「用第 N 张卡」（`HandleUseCardKey`）；**删了 `DebugTowerTags`**（反射变更，需重启编辑器）。

**资产（Content 不进版本库）**
- 新建 `/Game/_Blueprints/Data/Card/DT_Card`，行结构 `FTDCardDef`，三行（行名 = 卡牌 tag）：`TD.Card.Mage.Single` / `.Splash` / `.Slow`；
  `TowerTag` 填对应 `TD.Tower.Mage.*`，`CooldownSeconds` 自定。表没建 / 缺行时红字提示「DT_Card 里没有卡…」。

**怎么验**（12.14 用户实测通过）
- 进 `TDMap` 按 `1/2/3`：`[Card] 使用「…」· 花费 N · 冷却 Xs` + `[Economy] 金币 …`；再按同一张 → 红字「冷却中 …」；
  冷却结束 → `[Card] 「…」冷却结束`，再按又能用；金币不够 → 红字「金币不够（需要 …，现有 …）」。

**12.15 收尾清理**
- `CanUseCard` 原来 `IsCardReady` 查一遍卡表、再查卡表 + 塔表、`GetCost` 又查两遍；收成拿到 `TowerTag` / `TowerClass` 后直接算价。
- `ServerUseCard` 里的 `if (!PlayerState) return;` 是死分支（`CanUseCard` 已保证非空且钱够），删掉；调试打印直接读已查到的卡表行。
- 控制器头文件里过期的「12.15 卡牌做好后…」注释更新掉了。
- **刻意没动的**：`UseSerial` + `LocalCooldowns`（复制的是起冷却那一刻的剩余秒数，序列号用来认出「服务器又起了一次冷却」，
  少了它冷却刚结束马上再按会提前显示可用）；`Cooldowns` 冷却结束只把 `Remaining` 清 0 不删元素（最多 3 项，省数组增删）；
  `BeginCooldownOnServer` / `GetHand` / `OnDeckChanged` / `GetCardDeck`（12.16 / 12.17 的入口，留着明天直接用）；
  `RequestUseCard` 本地预判 + `ServerUseCard` 再校验（权威边界，和放置流程同一套路，不能合并）。

**下次第一条（12.16）**
- 卡牌→建造联动：点卡先 `CanUseCard` 再 `StartTowerPlacement(TowerTag)`（tag 用 `GetTowerTag`）；确认放置走
  `ServerRequestPlaceTower`（服务器再判 `IsCardReady` + 扣钱 + 落塔，成功后调 `CardDeck->BeginCooldownOnServer(TowerTag)`）；
  Esc / 右键取消则什么都不扣、不进冷却。数字键这条「直接用卡」临时入口换掉或删掉。

### 12.16 进度（卡牌→建造联动 + 时间被动收入，用户实测通过）

- 选卡：`UTDCardDeckComponent::RequestUseCard` 只做本地预判（失败红字 = 钱不够提示），通过就调
  `ATDPlayerControllerBase::StartTowerPlacement(CardTag)` 进放置模式；数字键 `1/2/3` 保留为选卡键，
  12.17 HUD 卡牌栏以后走同一个入口。**删了 `ServerUseCard`**：点卡不再扣钱 / 进冷却，扣费和起冷却都挪到落塔成功。
- 确认：`ServerRequestPlaceTower(CardTag, Cell)` 只带卡 tag（塔 tag 由卡表推，客户端传不了假）；
  服务器 `CanUseCardByTag`（在手牌 / 冷却 / 金币够）+ 网格 `CanBuildAt` → 先扣钱 → `SpawnTowerOnServer`
  （失败 `ServerAddGold` 原样退回）→ 成功后 `CardDeck->BeginCooldownOnServer(CardTag)`。Esc / 右键取消只销毁 Ghost。
- 控制器新增 `PlacingCardTag`（这次放置是哪张卡开的，`EndPlacementSession` 清掉）；`UTDCardDeckComponent::CanUseCardByTag`
  先确认卡在手牌再走 `CanUseCard`，客户端预判和服务器校验共用这一份。
- 时间被动收入：`ATDPlayerStateBase` 的 Tick 只在权威端、且 `PassiveIncomeInterval` / `PassiveIncomeAmount` 都 > 0 时由 BeginPlay 打开
  （没配就不 Tick），每 `PassiveIncomeInterval`（默认 5s）走 `ServerAddGold(PassiveIncomeAmount)`（默认 10）；
  `ServerResetGold` 清零累计秒数。击杀赏金原来就有。
- **怎么验**：进 `TDMap` 按 `1` → Ghost 跟光标 → 左键放下 → `[Build] 落塔成功` + 金币 -造价 + `[Card] …冷却结束` 后可用；
  放之前 Esc / 右键 → `[Build] 已取消放置`，金币和冷却都不动；金币不足点卡 / 悬停 / 确认都出中文原因；挂机看金币每 5s +10。

**收尾清理**
- `ServerRequestPlaceTower` 不再自己查塔表 / 问 CDO 造价，统一走 `CardDeck->GetCost(CardTag)`（`CanUseCardByTag` 已保证塔类存在，删了那段防守分支）；
  `HandleConfirmClicked` 的打印造价也从 Ghost 那条改成同一个入口，造价只有一个查法。
- `ATDPlayerStateBase`：Tick 开关只由 BeginPlay 按「权威 + 配置有效」决定（没配就根本不 Tick），
  `TickPassiveIncome` 里只留一道防手开的 `HasAuthority`，不再重复判配置。
- **下次第一条（12.17）**：CommonUI HUD（金币 / 基地血 / 波次）+ 卡牌栏（含冷却遮罩，点卡走 `UTDCardDeckComponent::RequestUseCard`、
  置灰和原因用 `CanUseCard`，变化绑 `OnDeckChanged` / `OnGoldChanged`）。

### 12.17 进度（CommonUI HUD + 卡牌栏）

- **不用 AHUD**：HUD 全是 UMG 控件（AHUD 是废弃路子）。`ATDPlayerControllerBase::BeginPlay` 只给本地玩家
  `CreateWidget<UTDWidgetGameMain>(this, GameWidgetClass)` + `AddToViewport()`，`BP_PlayerController_TD` 的
  `GameWidgetClass` 指到 WBP HUD。
- **布局只在 WBP 里**：C++ 控件类不再自己建树，只认 `BindWidget` 绑上来的同名控件刷数值
  （12.17 收尾删掉了原型阶段 C++ 搭的 `BuildWidgetTree` 那套，见下面收尾清理）。
- 控件分层（`Plugins/GeniuxyTD/.../Widgets/`）：
  - `UTDWidgetGameMain : UGeCommonUserWidgetBase`：左上角 金币 / 基地血 / 波次，底部居中卡牌栏（`UTDWidgetCardList`）；
  - `UTDWidgetCardList : UCommonListView`：构造函数里定死 `EntryWidgetClass = UTDWidgetCardEntry`、横向、无选中
    （ListView 的 `EntryWidgetClass` 是 protected，没有公开 setter，只能子类填）；
  - `UTDWidgetCardEntry : UGeCommonButtonSelection` + `UTDCardEntryData : UGeListEntryDataObjectBase`：
    列表项就是按钮，点它 → `CardDeck->RequestUseCard(HandIndex)`。
  - **踩坑**：`UListViewBase::RebuildWidget` 在编辑器下校验 `EntryWidgetClass` 必须是**蓝图类**
    （`ClassGeneratedBy` 是 `UBlueprint`），填纯 C++ 类会被替换成一句报错文本
    「EntryWidgetClass [...] is not a Blueprint class」、卡牌栏整个不显示（坑 #16）。
    → 绕过：`UTDWidgetCardList` 构造函数里 `UTDWidgetCardEntry::StaticClass()->bCooked = true;` 后，纯 C++ 条目在 PIE
    里也能跑，原型树（无 WBP）看得见卡牌栏。
    美术 / 布局仍走 WBP 子类：建 `UTDWidgetCardEntry` 的 WBP 子类，再建 `UTDWidgetGameMain` 的 WBP 子类
    （或直接放个 `UTDWidgetCardList`），把列表的 `EntryWidgetClass` 指到那个 WBP 条目；控制器 `BP_PlayerController_TD`
    的 `GameWidgetClass` 指到 WBP HUD；WBP 条目接上后那句 `bCooked` 可以删。
- **波次要在客户端显示**，所以 `ETDWaveState` 从 `TDWaveSubsystem.h` 挪到 `Types/TDWaveDef.h`，`ATDGameStateBase` 加了一份
  复制镜像 `FTDWaveInfo`（`WaveIndex` + `State`，`ReplicatedUsing=OnRep_WaveInfo`）和 `OnWaveMirrorChanged`；
  `UTDWaveSubsystem` 每次状态/波号变化调 `SyncWaveInfoToGameState()` 推过去（真源仍是子系统，GameState 只复制 + 广播）。
  服务器调 `SyncWaveInfoOnServer` 时直接广播，客户端由 OnRep 广播 —— HUD 两端绑同一个来源。
  金币 / 基地血仍绑原来的 `OnGoldChanged` / `OnBaseHealthChanged`。
- 卡牌栏刷新：HUD 持有每张卡的 `UTDCardEntryData` 快照（`RefreshFromDeck` 用 `CanUseCard` 算能否用 + 原因），
  绑 `OnDeckChanged` / `OnGoldChanged` 时重填并 `OnDataChanged.Broadcast()` 让格子重画；
  格子 `SetIsEnabled` + `SetRenderOpacity(0.5)` 置灰、`StatusText` 显示原因；冷却遮罩是压在内容上的 `UProgressBar`
  （percent = 剩余/总时长，黑半透明），格子 `NativeTick` 只在冷却中逐帧刷遮罩和「冷却中 x.xs」。
- **命中测试踩坑**：HUD 根 Overlay、状态块、卡牌栏容器、ListView 全设 `SelfHitTestInvisible`，只有卡牌按钮接点击；
  不这么设 HUD 会把屏幕上的左键全吃掉，点地面放不了塔。
- **WBP 资产（12.17 补）**：`Content/_Blueprints/Widgets/TD/BP_Widget_CardEntry`（父类 `UTDWidgetCardEntry`）和
  `BP_Widget_GameMain`（父类 `UTDWidgetGameMain`，里面 `CardList` 的 `EntryWidgetClass` 已指向 `BP_Widget_CardEntry`），
  控件树是 `UTDWidgetBlueprintBuilder`（`BuildCardEntryTree` / `BuildGameMainTree`，编辑器 Python 调）搭的，
  绑定名和 C++ 的 `BindWidget` 对齐：`GoldText` / `BaseHealthText` / `WaveText` / `CardList`、
  `CardNameText` / `CostText` / `CooldownMask` / `StatusText`（改图只改这些控件的外观，别改名）。
  `BP_PlayerController_TD` 的 `GameWidgetClass` 已指到 `BP_Widget_GameMain`。
  重跑 builder 不会覆盖已有根控件的树（返回 false），要重搭就先把根删掉。
  （WBP 资产不进版本库；`bCooked` 那几行在 WBP 接上后就可以删了。）
- **卡牌快照要和实时判定对齐**：卡牌栏的「能不能用 / 原因」是 `UTDCardEntryData` 里算好的快照（只在重建/刷新时算），
  按键走的是实时 `CanUseCard` —— 两者不一致时 HUD 显示「金币不够」但按 1/2/3 仍能进放置。踩坑：`TryBindSources` 绑上
  `PlayerState` 时原来只 `RefreshGold()`，金币还没重置 / PlayerState 晚到时会留下旧快照，所以那里也要 `RefreshCardItems()`。
- **怎么验**：进 `TDMap`：左上角金币 / 基地血 / 波次和调试打印一致（按 4 刷怪、按 5 扣血、按 6 开波都看得到变）；
  点卡或按 1/2/3 → 进放置模式；放完塔金币减、那张卡压遮罩倒计时、到点恢复可点；金币不够时卡灰 + 显示
  「金币不够（需要 …，现有 …）」；冷却中显示「冷却中 x.xs」。

**收尾清理（12.17）**
- 删掉 WBP 接管布局后死掉的 C++ 搭树代码：`UTDWidgetGameMain::BuildWidgetTree` / `NativeOnInitialized`（空 override）、
  `UTDWidgetCardEntry::BuildWidgetTree` / `NativeOnInitialized`，连带 `SetupHudText` / `SetupCardText` 和
  `Overlay` / `SizeBox` / `VerticalBox` / `WidgetTree` 等 include。
- 滚动条隐藏只留 HUD 的 `NativePreConstruct`（加了 `CardList` 空保护）——WBP 模板里存的是 `Visible`，构造默认盖不住；
  `UTDWidgetCardList` 构造函数里重复的 `SetScrollbarVisibility` 删掉。
- PlayerState 绑定时刷卡牌快照用 `RefreshCardItems()`（只重算快照 + 广播），不用 `RebuildCardItems()`（那会重置
  ListView 的条目和 `UTDCardEntryData`）。
- `EntryClass` 元数据写在 `UTDWidgetCardList` 的 `UCLASS` 上（属性 meta 在设计师里读不到，坑 #16）；
  `UTDWidgetBlueprintBuilder` 留着——Content 不进版本库，WBP 丢了还能用它重搭（不想留可删，连 `Build.cs` 的
  `UnrealEd` / `UMGEditor` editor 依赖一起删）。

**12.18 塔等级表 + 升级 / 出售 + 选中（代码 + 资产都已完成，待 PIE 实测）**
- **等级 = 身份 tag（一级一行，复用两张现成的表，不另起重复结构）**：
  `DT_Actor_Tower`（`FTDTowerDef`）和 `DT_TowerBaseStats`（`FBaseStats`）**结构不改**，每级各占一行、行键是该级身份 tag
  （1 级 `TD.Tower.Mage.Single`、2 级 `TD.Tower.Mage.Single.L2`）；外观 / 能力 / 数值都按 tag 查表，不再有「留空沿用上一级」。
  能力也按级可不同：升级时按新级 `BasicAbilityTags` 做**差量**替换——只清「旧有、新没有」的（`ClearAbility`）、
  只授「新有、旧没有」的（`GrantAbilityByClass`），两级共用的那条 GA 原样保留（`ClearAbility` 会把它 End 掉、重置实例状态）；
  冷却不受影响：冷却 GE 是挂在塔 ASC 上的限时 GE（带冷却 tag），不随 ability spec 清掉，`CheckCooldown` 还是看 tag。
  开火事件 `AttackAbilitiesEventTags` 每次套表按新行刷新；出生那一批仍走 `BasicAbilities` 排队 → `ServerSideInit` 授予。
  升级关系单独一张 3 列小表 `DT_TowerUpgrade`（`FTDTowerUpgradeDef`：`FromTag` / `ToTag` / `UpgradeCost`，键列 `FromTag`），
  `FromTag→ToTag` 接成链：加等级 = 两张表各加一行 + 升级表加一行，代码不用动。
  等级 tag 只当数据表行键、代码不写死，登记在 `Config/DefaultGameplayTags.ini`（`+GameplayTagList=` 那几行）。
- **一个塔不重 Spawn，原地升级**：服务器把塔的 `ActorTag` 换成 `ToTag`（`ActorTag` 本来就复制），
  然后按新 tag 重套 `FTDTowerDef`（模型 / 材质 / 动画 / 索敌 / 炮口，换完网格再盖材质，反过来会被 `SetSkeletalMesh` 冲掉）
  并让 ASC `ReinitializeBaseAttributes()` 按新身份重读 `FBaseStats` 写属性 + `ApplyFullStatsEffect()` 把血拉满。
  客户端收到新 `ActorTag` 后走 `AGeActorBase::OnRep_ActorTag` → `HandleActorTagChanged()` 自己重套外观（属性等属性集复制）。
  取等级的接口叫 `GetTowerLevel()`（别叫 `GetLevel`：`AActor::GetLevel()` 返回 `ULevel*`），等级 / 满级 / 卖价都沿升级链数出来。
- **升级 / 出售顺序**：和放塔一致「先校验 → 再扣钱 → 再生效」，`ServerRequestUpgrade` / `ServerRequestSell` 挂在塔上
  （塔的 Owner 是造它的控制器，天然归属校验）；升级缺 `FTDTowerDef` / 属性行时把金币原样退回并换回旧 tag；
  出售返还 **已投入（1 级 `BaseGold` + 升级链上已付的 `UpgradeCost`）× 70%**（`SellRefundRatio` 常量，12.20 挪表），
  `Destroy()` 后 EndPlay 的 `ReleaseOccupation` 自动退格。
- **上游加的两个通用能力**（都不是塔防专用）：`AGeActorBase::ActorTag` 加 `ReplicatedUsing=OnRep_ActorTag` +
  `virtual HandleActorTagChanged()`（身份 tag 变了宿主自己重套）；`UGeAbilitySystemComponent::ReinitializeBaseAttributes()`
  （按当前身份重读基础属性表，缺行返回 false 不动属性）。
- **选中与面板**：控制器 `SelectedTower` + `OnTowerSelectionChanged`；左键在放塔时确认落塔，否则 `FindTowerAtCursor`
  选最近的塔，点空处 / 右键 / Esc / 进放置模式都清选中；被选中塔销毁后
  `PlayerTick` 用 `IsExplicitlyNull()` + `IsValid()` 判失效并清掉（弱指针失效后 `Get()` 是空，不能只看它）。
  光标落格 `ATDGridVolume::GetCellUnderCursor` 不再用 `World->GetFirstPlayerController()`（listen server 的
  `PlayerControllerList` 里混着各客户端的服务器侧 PC，第一个不一定是本机玩家，`DeprojectMousePositionToWorld`
  拿不到 `ULocalPlayer` 就返回 false）：改成由调用方（控制器）传自己的 `this`，网格自己的悬停高亮不传时
  取 `GetFirstLocalPlayerFromController()`；不是本地控制器一律返回 false。
  **点塔命中按塔的包围盒算**（`GetComponentsBoundingBox(true)` + `FMath::LineExtentBoxIntersection`，取最近的一座），
  不再按「光标下的地面格」：透视相机（弹簧臂 2000、pitch -65°）下点塔身 / 塔顶时，光标射线落到地面会偏到
  后面的格子，越靠屏幕边缘偏得越多（中间好点、右下角点不中就是这个原因）。
  悬停提示：`PlayerTick` 里 `UpdateHoverCursor` 用同一个命中判断，没在放塔且悬停到塔 → 光标换成淡绿色箭头
  （`SGeSelectableCursor`（`GeniuxyCommon/Widgets/Cursors/GeSelectableCursor.h`，原 `SHoverTowerCursor` 挪进 Common 并改名）+ `UGameViewportClient::SetSoftwareCursorWidget(Default, ...)`），离开恢复系统默认。
- **面板**：`UTDWidgetTowerDetail`（`BindWidget`：`TowerNameText` / `LevelText` / `StatsText` / `UpgradeButton` / `SellButton`，
  按钮是 `UGeCommonButtonBase`，用它的 `OnClicked()` 非 Dynamic 事件）；控制器建它（`TowerPanelClass`，和 `GameWidget` 分开建，
  没选中时自己 `Collapsed`）；绑控制器选中 / `PlayerState::OnGoldChanged` / 塔 `OnTowerChanged` 三份委托，不轮询。
  面板位置跟着选中单位的屏幕位置：**优先右下，放不下依次左下 / 右上 / 左上**，四个都放不下夹回视口
  （`NativeTick` 里 `ProjectWorldLocationToWidgetPosition` + WBP 里 `TowerPanelRoot` 的 `CanvasPanelSlot`，
  `TowerPanelRoot` 用 `GetWidgetFromName` 运行时取，不加 BindWidget 不用重编 WBP；位置没变就不写 slot）。
  **踩坑**：面板显示用 `SelfHitTestInvisible`（UUserWidget 默认就是它），写成 `Visible` 会让铺满全屏的根
  CanvasPanel 把整屏世界点击全吞掉 —— 选中一座塔之后其他塔就点不动了；只有 Border / 按钮自身可点。
- **资产（命令里用 Python 建好了）**：`DT_Actor_Tower` / `DT_TowerBaseStats` 各加了 3 行 2 级（tag 加 `.L2`，
  升级价 75、伤害约 ×1.5、射程 ×1.1、间隔 ×0.8，外观先照抄 1 级）；`DT_TowerUpgrade` 3 行（L1 → L2，75 金）；
  `DT_TowerLevel` 已删；`Config/DefaultGameplayTags.ini` 登记了 3 个 `.L2` tag（不登记的话 FGameplayTag 导入会被清成空）；
  `DT_Actor_Tower` 三行补了 `DisplayName`（单体 / 减速 / 溅射法师塔）；
  `BP_Button_TowerAction`（父类 `UGeCommonButtonBase`，根是 `CommonButtonTextBlock`）+ `BP_Widget_TowerDetail`
  （父类 `UTDWidgetTowerDetail`，`CanvasPanel` → 右上角 `Border` → `VerticalBox`：3 个文本 + 2 个按钮）；
  `BP_PlayerController_TD` 的 `TowerPanelClass` 已指到 `BP_Widget_TowerDetail`。
- **WBP 是一次性编辑器工具搭的（12.18 收尾已删）**：5.4 的 Python 拿不到 `UWidgetTree`，当时临时加过
  `UTDWidgetBlueprintBuilder`（`#if WITH_EDITOR` + Build.cs 的 UnrealEd / UMGEditor 编辑期依赖），由编辑器 Python 调用
  搭 `BP_Button_TowerAction` / `BP_Widget_TowerDetail` 的树；资产已存进 P4，收尾时把工具连同那两个编辑期依赖一起删了。
  踩过的坑：① WBP 刚 `create_asset` 会立刻编一次（树还空，会报 BindWidget 警告），搭完树后再 `compile_blueprint` 一次就干净；
  ② Live Coding 补丁下新加的 C++ 类 Python 的 `unreal` 模块还不认识，要
  `unreal.find_object(None, "/Script/...Default__...").call_method("C++函数名", (args))` 走 CDO + 反射调用，重启编辑器后才正常；
  ③ 编辑器开着时命令行 build 报 `Live Coding is active`，关掉编辑器后正常编一次，把补丁里的改动落回主 DLL；
  ④ 编辑器关着也能改表：`UnrealEditor-Win64-DebugGame-Cmd.exe <uproject> -run=pythonscript -script=<py> -unattended -nosplash -nullrhi`
  （数据表操作全在 Python 里做，日志看 `Saved/Logs/StoneDefence.log`）；P4 的 UpdateStatus 会刷一堆 "not in client view" 错误不影响脚本执行。

**12.18 后补：敌人模型也走表（12.19 前置，已改代码，待重启编辑器填表）**
- `FTDEnemyDef` 学 `FTDTowerDef` 加了三个软引用：`BodyMesh`（骨骼网格，留空仍是占位圆柱）、
  `BodyMaterial`（整身材质，留空用网格自带的，换色皮走这里）、`MoveAnimation`（走 / 跑循环动画，留空不播）。
- `ATDEnemyBase::BeginPlay` 按 `CharacterTag` 查 `DT_Actor_Enemy` 套外观，服务器 / 客户端各自套（网格不复制），
  有了网格就隐藏 `PlaceholderMesh`。
- 骨骼网格的 -90 yaw 和落脚点（Z 落到胶囊底面；Mannequin / Paragon 小兵都朝 +Y、脚底在原点）统一提到
  `AGeCharacterBase` 构造函数里，所有角色共用。
- **动画先用单节点 `PlayAnimation` 循环播**（和塔的待机动画一个路子），不建 ABP：敌人位移走路径推进组件、
  没走 CharacterMovement，`UGeAnimInstanceBase` 读到的速度恒为 0，速度驱动的 ABP 现在拿不到输入；
  状态机（Idle/Move/Attack/Hit/Death + 混合）仍按原计划 12.24 再接 ABP。
  Paragon 小兵的动画都是 `enable_root_motion=false` 的原地动画，单节点播正合适（骨架要跟网格对上：
  Melee / Ranged 共用 `Minion_Lane_Core_Skeleton`，Siege / Super 各用各的）。
- 待办：编辑器重启后把 `DT_Actor_Enemy` 3 行的 `BodyMesh` / `MoveAnimation` 指到 `Content/ParagonMinions`
  （Down_Minions 的 Melee / Ranged / Siege / Super 各一个 Dawn；换色用 Dusk 同名网格 —— Dusk 没有自己的
  Skeleton，依赖 Down_Minions；飞行兵没有飞行小兵动画，先留空）。
- 踩坑：`ACharacter` 自带成员 `Mesh`，局部变量别叫 `Mesh`（C4458 按错误报）。

**12.19 进度（敌人 AI 状态机 + 受击反馈，已收尾）**
- 状态机在 `ATDEnemyBase` 里（不挂 AIController）：`ETDEnemyState { Moving, Attacking, Exploding }`（枚举在 `TDEnemyDef.h`），
  `EnemyState` 用 `Replicated` 复制（客户端暂不读，留给以后按状态切表现）；切换走 `SetEnemyState`（调试打屏已删）。
- 到点行为配在 `DT_Actor_Enemy` 的 `ArriveBehavior`（`ETDEnemyArriveBehavior`）：`AttackBase` = 停在终点，先等一个
  `AttackInterval` 再由 Tick 打第一下（不立刻打），之后按属性集的 `AttackInterval` 周期性打（伤害 = 属性集的 `AttackDamage`，都来自 `DT_EnemyBaseStats` 的
  `BaseAttackDamage` / `BaseAttackInterval`，3 行已补成 1 / 1s；属性 ≤ 0 就不打，不会刷屏）、期间仍算波次存活；
  `Explode` = 到点一次伤害后销毁（不结算赏金，已通知波次离场）。`ATDEnemyBase` 原来的 `BaseDamage` / `AttackInterval`
  类字段已删。`TD.Enemy.Fast` 已设成 `自爆`，其余默认 `攻击基地`；飞行兵走 `FinishFlight → HandlePathFinished`
  同一入口。`ATDEnemyFlying` 的 Tick 仍会先跑基类 Tick（僵直判定 / 周期攻击都在基类）。
- **僵直改成 GE（和 `UGE_Slow` 一个路子，名字叫 `UGE_Stagger`，不是 GE_Stun）**：`GeniuxyGAS/.../Effects/GrantTag/GE_Stagger`，
  Duration 型（0.2s，和 `UGE_Slow` 一样是 GE cpp 里的文件内常量，不对外暴露）+ 按目标限 1 层、再中刷新时长，授予 `Ge.Stats.Staggered`
  （`StatsTags::Ge_Stats_Staggered`，Common）；「这发子弹会不会把敌人打僵直」由命中 GE 的
  `OnApplicationGameplayEffects` 决定：`UGE_DamageStagger`（伤害 + `UGE_Stagger` + 闪红 cue）给单体 / 溅射塔的
  `GA_Shoot_*` 当 `ProjectileHitEffect`；减速塔的 `UGE_DamageSlow` 只有伤害 + 减速，不带僵直（要的话在它的
  AdditionalEffects 里自己加一条 `UGE_Stagger`）；以后轮到 `GE_Stun`（眩晕状态 + 眩晕动画）时另起，不和僵直混。
  敌人侧：`ATDCharacterBase::IsStaggered()` 读标签，`ATDEnemyBase::GetEffectiveMoveSpeed()` 僵直时按 0（走 / 飞推进据此停步），
  Tick 僵直期间也不推进攻击冷却；原来的 `HitStunRemaining` 计时器、`ApplyHitFeedback` 的硬直部分、子弹的
  `HitStunDuration` 字段都删了（僵直时长以后要按塔 / 按子弹调就做 `UGE_Stagger` 子类覆盖）。
- 受击闪红改挂在 **GE 的 `GameplayCues`** 上（只挂 `UGE_DamageStagger`，基础 `UGE_Damage` 不带，免得主项目
  英雄受伤也闪）：`UGE_DamageStagger` 构造函数里 `GameplayCues.Add(Ge_Cue_HitFlash)`（tag 放 Common
  `CueTags::Ge_Cue_HitFlash` = `GameplayCue.Ge.HitFlash`）；Instant GE 应用完由 GAS 自动 `Executed` 多播到目标两端
  （`InvokeGameplayCueExecuted_FromSpec`，和原 `NetMulticast_PlayLocalCue` 是同一路 ASC 多播），子弹 / 敌人的手写
  `ApplyHitFlash` 整段删了（`TDSplashProjectile` 给每个溅射目标各 apply 一次 spec，也就各自闪一次）；
  `UTDGameplayCue_EnemyHit` 不再读 `RawMagnitude`（GE 没配 `MagnitudeAttribute`，它是 0），闪红时长直接用
  cue 自己的 `FlashDuration`（默认 0.2s，和僵直默认值对齐，cue 不再 include GE_Stagger.h）；TD 模块 `StartupModule` 把 Notify 登记到 `CueTags::Ge_Cue_HitFlash`
  （原来的 `TDTags::TD_Cue_Enemy_Hit` 删了）。减速塔的 `UGE_DamageSlow` 只有伤害 + 减速，既没有僵直也没有闪红 cue。
- 资产：新建 `/Game/_Blueprints/Materials/M_TDHitFlash`；顺带修了 `TD.Enemy.Fast` 的 `MoveAnimation`——原来指到
  `Animations/Siege`（Siege 骨架，和 Core 骨架的网格对不上、播不了），改成 `Animations/Ranged/Jog_Fwd_NonCombat_A`。
- 怎么验：`4` 刷怪：走到终点后基地血按属性表的 `AttackInterval` 往下掉（快速兵到点自爆消失）；塔打到时
  敌人闪红 + 短暂停步（僵直期间不移动 / 不攻击）。

- 波次节奏挪出代码：新增 `UTDWaveSettings`（`Plugins/GeniuxyTD/.../Public/Wave/TDWaveSettings.h`，UDeveloperSettings，
  **Project Settings → Game → TD Wave**），配 `bAutoStartFirstWave` / `FirstWaveDelay` / `BetweenWavesDelay`，
  存 `Config/DefaultGame.ini` 的 `[/Script/GeniuxyTD.TDWaveSettings]`；`UTDWaveSubsystem` 里原来那三个写死字段已删。
  （12.20 已改名 `UTDGameSettings` 并挪到 `Public/DeveloperSettings/`，见下面 12.20 进度。）

**收尾清理（12.19）**
- 删多余通道：`OnRep_EnemyState`（空壳，属性改回纯 `Replicated`）、`ATDEnemyBase::ApplyHitFeedback` / `ApplyHitFlash`、
  `ATDProjectileBase::ApplyHitFlashTo` + `HitStunDuration`、`TDTags::TD_Cue_Enemy_Hit`、`UGE_Stagger::GetStaggerSeconds`
  （闪红时长回到 cue 自己的 `FlashDuration`）；未用 include 一并删（`TDEnemyBase.cpp` / `TDProjectileBase.cpp` 等）。
- 术语统一成「僵直」（`TDEnemyFlying.cpp` / `TDPathFollowComponent.cpp` / `TDCharacterBase.h` 的注释）；
  `GA_Shoot_Single.h` / `GA_Shoot_Splash.h` 注释补上命中 GE 也换成了 `UGE_DamageStagger`；
  `TDEnemyDef.h` 写明数值都在 `DT_EnemyBaseStats`（含攻击力 / 攻击间隔）。

**下次第一条（12.20）**：配置收口——塔等级 / 敌人 / 波次 / 卡牌全走表、缺行报错；一张总表看全部数值；提前开波奖励。

### 12.20 进度

**① 配置收口（全局数值收进 `UTDGameSettings`）**
- `UTDWaveSettings` 改名 **`UTDGameSettings`**（`Public/DeveloperSettings/TDGameSettings.h`，
  Project Settings → Game → TD Game），ini 段改成 `[/Script/GeniuxyTD.TDGameSettings]`。
- 新增 `StartingGold` / `PassiveIncomeInterval` / `PassiveIncomeAmount` / `SellRefundRatio` / `MaxBaseHealth`；
  原来散在 `ATDPlayerStateBase`（3 个 EditDefaultsOnly）、`ATDGameStateBase`（`MaxBaseHealth`）和
  `TDTowerBase.cpp` 的 `SellRefundRatio` 常量都删了，统一 `GetDefault<UTDGameSettings>()` 读。
- 四张表（塔等级 / 敌人 / 波次 / 卡牌）走表 + 缺行报错在前几天已做完，这一项没动。
- 反射变更（删了 4 个蓝图可配属性 + 改了 ini 段名）：**需重启编辑器**。
- 怎么验：Project Settings → Game → TD Game 改起始金币 / 基地血 / 出售返还 / 被动收入，重进 PIE 看金币、基地血、面板卖价跟着变。

**② 一张总表看全部数值（游戏内调试面板）**
- 新增 `UTDWidgetDebugPanel`（`Widgets/TDWidgetDebugPanel.h/.cpp`）：`BuildSummaryText()` 从各表实时拼
  多行文本（全局配置 / 塔 / 塔属性 / 升级 / 敌人 / 敌人属性 / 波次 / 卡牌 / 能力），`RefreshSummary()` 重读表刷新；
  表是静态数据，只在打开面板时重读，不逐帧刷。
- 控制器：**F1 开关**（`HandleToggleDebugPanel`），默认收起；`DebugPanelClass` 默认 `UTDWidgetDebugPanel`，
  `BP_PlayerController_TD` 已指到 `BP_Widget_DebugPanel`。
- 打开面板会自动抢键盘焦点（`SetVisibility(SelfHitTestInvisible)` + `SetFocus()`），点面板里也会重新抢
  （`NativeOnMouseButtonDown` 吃掉这次点击，不漏到世界）；`PanelBorder` / `PanelScroll` / `StatsText` 都是
  `BindWidget` 绑上来的，`NativeConstruct` 把边框 / 滚动框从 HitTestInvisible 改回可命中（边框 `Visible`，内边距也不漏），
  滚轮才能翻内容；关掉时把焦点还给视口。
- 滚轮屏蔽：滚动框滚到头事件会冒泡回 `UTDWidgetDebugPanel::NativeOnMouseWheel`，那里一律 `FReply::Handled()`
  吃掉，不冒泡到视口去缩放相机（光标在面板外时滚轮照常缩放）。
- 资产：`/Game/_Blueprints/Widgets/TD/BP_Widget_DebugPanel`（Canvas → Border → ScrollBox → `StatsText`，
  左上角 1000×760 固定尺寸可滚动），已存盘（P4 未提交）。WBP 树用一次性 C++ 工具 `UTDWidgetBlueprintBuilder`
  搭的（5.4 的 Python 拿不到 UWidgetTree），搭完该工具已删、`Build.cs` 的 UnrealEd / UMGEditor 依赖也删了。
- 怎么验：进 `TDMap` 按 F1 → 左上角出现总表；再按 F1 收起；改表后重进 PIE 再按 F1 显示新值。

**③ 提前开波奖励**
- `UTDWaveSubsystem` 支持叠波：`StartNextWave()` 不再拒绝「当前波还没打完」，数字键 6 任何时刻都能立刻开下一波；
  每条在出的波各自带一个 `FTimerHandle`（`ActiveWaves` 数组，元素 `FActiveWave` 定义在 `Types/TDWaveDef.h`，
  是子系统内部运行时状态、不是表行），出完自己的组才摘掉，全摘完才转 `Clearing` 等清场。
- 奖励发给所有玩家（`GameState->PlayerArray` 里每个 `ATDPlayerStateBase::ServerAddGold`）：
  波间 / 首波前倒计时期间提前开 = 省下的等待秒数（`WaveTimer` 剩余）× `UTDGameSettings::EarlyWaveGoldPerSecond`（默认 2 金/秒）；
  当前波还在出兵 / 清场时抢开没有倒计时 = 一次性 `EarlyWaveInstantBonus`（默认 10 金）。
  自动开波（定时器到点，`StartNextWave(false)`）不算提前、不给奖励。
- 最后一波还在打时按 6 不再提前判胜（要 `ActiveWaves` 空且存活 0 才走 `FinishAllWaves`）。
- 怎么验：波间倒计时（5s）里按 6 → 立刻开下一波 + 屏幕「提前 x.xs 开第 n 波，每人奖励 m 金」且金币对得上；
  出兵中按 6 → 两波同时出怪 + 屏幕「抢开第 n 波，每人奖励 m 金」（= `EarlyWaveInstantBonus`），HUD 显示最新一波。

**12.20 收尾清理（UTDWaveSubsystem 简化）**
- 合并小函数（私有 16 → 12 个）：`StartNextWave(bool bManualStart = true)` 收掉 `StartNextWaveInternal` / `StartNextWaveFromTimer`，
  `StartWave` 并进 `StartNextWave`；`HandleAllGroupsSpawned` 并进 `TryFinishWave`（转「清场中」、过波都在这收口）；
  `FinishAllWaves` 并进 `FinishCurrentWave`（没下一波直接判胜）；`SyncWaveInfoToGameState` 并进 `SetWaveState`
  （写 State + 广播 + 同步镜像一处）；新增 `ClearAllTimers` 给 `Deinitialize` / 判胜共用。
- `TryFinishWave` 加守卫：不在开波流程里（调试刷的怪离场 / 已判胜）不触发清场，免得刷怪死光被当成清场开下一波。
- 删掉当天留下的死代码：`UTDWaveSubsystem::OnWaveChanged` 原生多播（12.17 起 HUD 改看 GameState 镜像后已无订阅者）、
  无调用方的 `GetCurrentWaveIndex` / `GetTotalWaveCount` / `GetWaveState` / `GetAliveCount`（HUD 读 GameState 镜像、
  表行数直接 `TDWaveDefs::GetWaveCount()`）；`IsWaveInProgress` 只子系统自己用，改成 private。
  `UTDWidgetDebugPanel::TakeFocus`（只是 `SetFocus()` 的一行包装）删掉，调用方直接用 `SetFocus()`；
  `ATDPlayerStateBase::TickPassiveIncome` 里重复的配置有效性判断删掉（BeginPlay 没配就不开 Tick）。

**12.20 补：金币 HUD 延迟 1 秒（原因是 `APlayerState` 的默认复制频率）**
- 现象：PIE 是 `PlayNetMode=PIE_Client`（1 客户端），按 6 / 放塔后金币要 ~1s 才在 HUD 上变。
- 原因：金币挂在 `ATDPlayerStateBase`，而引擎 `APlayerState` 构造函数把 `NetUpdateFrequency = 1`（给计分板留的低频默认值），
  属性复制最多 1 秒一次；服务器逻辑其实立刻改了，客户端 `OnRep_Gold` 要等复制。基地血 / 波次在 GameState（AActor 默认 100Hz）所以不慢。
- 修：`ATDPlayerStateBase` 构造函数里 `NetUpdateFrequency = 30.f`（对 HUD 足够顺滑，又不像 100 那么费）。

### 12.20 收工

**做完（已提交：`e806ba0` 配置收口、`419a766` F1 调试面板、`d104725` 波次简化 + 抢开奖励 + PlayerState 提速）**
- ① 全局数值收进 `UTDGameSettings`（起始金币 / 被动收入 / 出售返还 / 基地血 / 波次节奏 / 提前开波两项奖励）；
  塔等级 / 敌人 / 波次 / 卡牌四张表走表已完成
- ② F1 调试总表面板：`UTDWidgetDebugPanel`（BindWidget 绑 `PanelBorder` / `PanelScroll` / `StatsText`）+
  `Content/_Blueprints/Widgets/TD/BP_Widget_DebugPanel`；打开 / 点击抢焦点，滚轮翻内容且不吃相机缩放
- ③ 提前开波：按 6 任何时刻都能叠波；倒计时里按剩余秒数给奖励、出兵 / 清场中抢开给一次性奖励，都发给所有玩家
- 当天修的两个坑：`APlayerState` 默认 `NetUpdateFrequency = 1` 让客户端金币 HUD 晚 1 秒（改 30Hz）；
  调试面板全 `HitTestInvisible` 导致滚轮穿透去缩放相机（改可命中 + `NativeOnMouseWheel` 吃掉）
- 收尾清理：波次子系统私有函数 16 → 12；删没有调用方的 `OnWaveChanged` 等 5 个接口；`TakeFocus`、Tick 里的重复配置判断

**待做（用户侧）**
- P4：提交新增的 `Content/_Blueprints/Widgets/TD/BP_Widget_DebugPanel.uasset` 和改动的 `BP_PlayerController_TD.uasset`
- 收尾清理这批改动已暂存未提交（`Docs/TowerDefensePlan.md` 与几个源文件）

**明天第一条（12.21）**
- ① 10 波难度曲线（`DT_Wave` / `DT_EnemyBaseStats`）+ 基地血 / 金币产出平衡（`UTDGameSettings`）
- ② 结算面板 + 重开：10 波能跑完，能赢也能输，重开不残留

### 12.21 收工

**做完**
- ① 10 波难度曲线 + 基地血 / 金币产出平衡：数值沿用现表（`DT_Wave` / `DT_EnemyBaseStats` / `UTDGameSettings`），
  被动收入 `PassiveIncomeAmount` 默认值调到 1。
- ② 结算面板 + 重开：已实测通过。
  - 胜负收口：`ATDGameStateBase` 加复制属性 `GameResult`（`ETDGameResult`：None / Victory / Defeat）+ `OnGameResultChanged`，
    `SetGameResultOnServer` 只认第一次。`ATDGameMode` 判：基地血归零 → `EndGame(Defeat)`，波次镜像转 `Victory` →
    `EndGame(Victory)`；结束后 `UTDWaveSubsystem::HandleGameEnded()` 摘定时器、清存活计数并转 Idle。
    是否结束统一读 `ATDGameStateBase::IsGameEnded()`（GameMode 的 `bGameOver` / `IsGameOver` 已删，不另存一份）。
  - 结算面板：`UTDWidgetGameResult`（只 BindWidget + 刷新）+ WBP `Content/_Blueprints/Widgets/TD/GameResult/BP_Widget_GameResult`，
    `BP_PlayerController_TD` 的 `GameResultWidgetClass` 指过去；「再来一局」按钮是 `UGeCommonButtonImage`，走原生 `OnClicked()`。
    控制器本地玩家在 `BeginPlay` 建、`AddToViewport(10)`。
  - 重开：`ATDGameMode::RestartMatch()`（服务器，入口 `ATDPlayerControllerBase::ServerRequestRestart`）——
    销毁场上塔 / 敌人 / 子弹（塔的 EndPlay 放开格子占用）→ 复位结果 / 基地血 / 每个玩家金币 / 卡牌冷却 / 波次
    （`UTDWaveSubsystem::ResetForRestart` 重排自动首波）→ **不重建关卡**。结束后被动收入停、残余敌人不结算赏金、
    控制器收起 Ghost / 选中并拦截左键与服务器放塔请求。客户端本地卡牌倒数在 `OnRep_Cooldowns` 里一起清。
- 控件基类：新增 `UTDCommonUserWidgetBase`（`Widgets/TDCommonUserWidgetBase.h/.cpp`）：
  - Lookup：`GetTDController` / `GetTDPlayerState` / `GetTDGameState` / `GetCardDeck`；
  - 共享数据源指针赋值：`BoundController` / `BoundPlayerState` / `BoundGameState` / `BoundCardDeck`，
    `NativeConstruct` 查、`NativeTick` 晚到补查、`NativeDestruct` 清空（实例变了才改指针）；
  - 委托仍由子类自己挂 / 摘：基类只在指针变化时回调 `On*SourceChanged(Old, New)`（解绑时 New = nullptr）。
  - `UTDWidgetGameMain` / `UTDWidgetTowerDetail` / `UTDWidgetDebugPanel` / `UTDWidgetGameResult` 都继承它；
    塔详情额外的 `BoundTower`（选中塔）仍自己管。
- 收尾清理：删 `ATDGameMode::bGameOver` / `IsGameOver`（统一读 `IsGameEnded`）、`SetGameResultOnServer` 里重复的结算打屏、
  结算面板的默认布局兜底 / 多余 `UFUNCTION` / 没用到的 include；建 WBP 的一次性工具与临时编辑器依赖搭完即删。

**待做（用户侧）**
- 重启编辑器并正常编译一次（新增 `UTDCommonUserWidgetBase` 且改了控件继承关系，Live Coding 补丁不落盘）
- P4：提交新增 / 改动的 Content 资产（`BP_Widget_GameResult`、`BP_PlayerController_TD`、`BP_Widget_TowerDetail`、
  `BP_Button_Image_Base`、`BP_GameMode_TD` 等）
- 源码改动已暂存未提交

**明天第一条（12.22）**
- ① 暂停 / 2 倍速
- ② 基地受击反馈 + 失败流程：失败后能完整重来一局

### 12.22 修：联机点别人的塔提示「没有归属玩家」+ 只允许选中自己的塔

- 原因：`AController` 构造函数 `bOnlyRelevantToOwner = true`，别人的 PlayerController 不复制到本端；
  塔的 `Owner` 是造它的控制器，所以在别人客户端上 `GetOwner()` 取到空 → `GetOwnerPlayerState()` 返回空 →
  升级按钮提示「这座塔没有归属玩家」。PlayerState 本身是 `bAlwaysRelevant`（各端都有、`GameState->PlayerArray` 里也在），
  只是不能顺别人的控制器链去拿。
- 修：`ATDTowerBase` 加复制的 `OwnerPlayerState`（服务器 `BeginPlay` 从 Owner 控制器写一次），
  `GetOwnerPlayerState()` 优先返回它，服务器上字段还没填时仍顺 Owner 链兜底。
- 选中：`FindTowerAtCursor` 只返回归属 = 本地 PlayerState 的塔，别人的塔点不中、也不换悬停光标。

### 12.22 收工

**① 暂停 / 2 倍速（联网）**
- 权威：暂停走引擎的 `AWorldSettings::PauserPlayerState`（服务器 `Requester->SetPause(true/false)`，属性自带复制，客户端世界跟着停）；
  倍速写 `AWorldSettings::TimeDilation`（同样是复制属性）并 `ForceNetUpdate`。
  `ATDGameMode::TogglePauseOnServer` / `ToggleGameSpeedOnServer` 收口，客户端只发请求，自己不改时间。
- 输入：`ATDPlayerControllerBase` 绑 `F9` 暂停 / `F2` 倍速，两条都 `.bExecuteWhenPaused = true`（暂停时也要能按）→ Server RPC
  `ServerTogglePause` / `ServerToggleGameSpeed` → GameMode。其余按键暂停时自动失效（默认 `bExecuteWhenPaused = false`）。
- 状态只在 WorldSettings 上，不另存镜像：暂停 = `GetPauserPlayerState() != nullptr`，倍速 = `TimeDilation`（同一 Actor 同一通道
  原子复制）。HUD / 控制器的暂停拦截 / 塔的升级出售拦截都直接读这两个引擎值，客户端世界停住和 HUD 显示同一帧生效。
- 倍速值：`UTDGameSettings::FastGameSpeedMultiplier`（默认 2，Project Settings → Game → TD Game → Simulation），F1 总表也加了「倍速」。
- 暂停期间拦口子：控制器 `StartTowerPlacement`、`ServerRequestPlaceTower`、`ServerSpawnDebugEnemy`、`ServerDebugDamageBase`、
  `ServerRequestStartWave`，塔的 `RequestUpgrade` / `RequestSell` 与两个 Server RPC（UMG 按钮暂停时还能点，两端都要拦）；
  按 F9 即将暂停时控制器本地先收掉 Ghost 和选中（客户端要等复制过来才停，这段空档 PlayerTick 还在跑）。
- 结束 / 重开：`ATDGameMode::ResetTimeControlOnServer()`（`ClearPause` + 倍速回 1x + `ForceNetUpdate`），
  `EndGame` 和 `RestartMatch` 都调；结束后 F9 / F2 无效。
- HUD 常驻显示：`UTDWidgetGameMain` 的 `SpeedText`（`BindWidget`，WBP `BP_Widget_GameMain` 里已有同名 `UCommonTextBlock`）；
  文字由 `UpdateSpeedText()` 在 `NativeTick` 里比对引擎的暂停 / 倍速状态后刷新（已暂停黄 / 2x 青 / 1x 白）。
  早期为不依赖 WBP 资产写的运行期补建 `EnsureSpeedText()` 已删。

**② 基地受击反馈 + 失败流程**
- `ATDGameStateBase` 加 `OnBaseDamaged(Damage)`：服务器 `SetBaseHealth` 和客户端 `OnRep_BaseHealth` 都拿上一次血量算掉血，
  回满血（重开）不触发。
- HUD：基地血文本闪红 + 水平抖动 + 末尾显示 `-X`，0.25s 后还原成 WBP 原色 / 原偏移并刷新文字。
- 相机：`ATDCameraPawn::AddShake(Strength)` 按伤害给幅度（8 + 伤害×4，夹到 50cm），Tick 里衰减、写到相机相对偏移上；
  基地受击走 GameplayCue：`TDTags::TD_Cue_BaseHit`（`GameplayCue.TD.BaseHit`）+ 原生 Notify `UTDGameplayCue_BaseHit`
  （模块 `StartupModule` 里 `RegisterNativeNotify`），控制器本地 `HandleBaseDamaged` 用
  `GeGameplayCue::ExecuteLocal(相机 Pawn, ..., MakeParams(..., Damage))` 直接发（基地血没有 ASC 也能用，ExecuteLocal 不经 ASC），
  幅度参数放 Notify 里，各端各播各的，不复制；`AddShake` 保留成公共接口给别处复用。
- 失败流程：判负（基地血归零 → `EndGame(Defeat)`）→ 停波次 → 结算面板 → 再来一局沿用 12.21；失败 / 胜利那一刻
  `ResetTimeControlOnServer` 把 2x / 暂停都复位，保证结算在 1x 且可重开。

**12.22 修：暂停中切倍速 HUD 不刷新 + 客户端「先暂停再位移」**
- 原因：暂停 / 倍速最早做成 `ATDGameStateBase` 的复制镜像，而世界停不停是 `WorldSettings::PauserPlayerState` —— 两条通道到达时机
  不同步（客户端先看到 HUD 文字变了、世界还没停，插值继续把怪往前追一段再停）。另外暂停后 `UWorld::TimeSeconds` 不再推进，
  而 `UNetDriver::ServerReplicateActors_BuildConsiderList` 用 `World->TimeSeconds <= NextUpdateTime` 过滤待复制 Actor，
  没 `ForceNetUpdate` 的 GameState 暂停期间根本不会重发（日志实锤：暂停里按 F2 服务器切了 2x/1x，客户端文字停在旧值，继续后才跳到 1x）。
- 修：删掉 GameState 上的 `bSimulationPaused` / `GameSpeedMultiplier` / `OnTimeControlChanged` 镜像；暂停、倍速直接读
  `WorldSettings`（每次改完 `ForceNetUpdate` 绕过暂停期过滤，同一 Actor 同一通道原子复制）。HUD 在 `NativeTick` 里比对这两个值
  变了才重刷文字；控制器 / 塔的暂停判断同样读引擎状态。客户端从不调 `SetPause`（引擎在 `NM_Client` 下也是空操作），
  停不停完全由服务端复制的 `PauserPlayerState` 决定。

**12.22 再修：暂停生效那一帧还会多走一帧**
- 引擎 `UWorld::Tick` 的顺序是「先锁存 `bIsPaused = IsPaused()`，再 `TickDispatch` 收包」：客户端收到
  `PauserPlayerState` 的这一帧 `bIsPaused` 还是旧值，敌人 / 塔 / 子弹的 Tick 会多跑一帧（2x 速度下肉眼就是
  「已暂停了怪还往前挪一下」）；服务器处理暂停 RPC 的那一帧同理。
- 修：统一收口到 Common 的 `AGeActorBase::TickActor` / `AGeCharacterBase::TickActor` / `AGePlayerStateBase::TickActor`
  （`TickType != LEVELTICK_PauseTick` 且 `World->IsPaused()` 时直接 return，塔 / 子弹 / 敌人 / 飞行敌人 / PlayerState 全覆盖）；
  组件 Tick 不经过 Actor 的 `TickActor`，所以只剩 `UTDPathFollowComponent::TickComponent` 保留那一句补拦。
  暂停状态仍只有服务器能写（复制 `PauserPlayerState`），客户端只是读；剩下的只有 RPC 往返的 1~2 帧延迟。
- 小工具上提：原 `TDTowerBase.cpp` 匿名命名空间的 `ApplyToMesh` / `IsGamePaused` 收进 Common：
  `Utils/GeMeshHelper.h`（`GeMesh::ApplyMaterialToAllSlots`）和 `Utils/GeWorldHelper.h`（`GeWorld::IsPaused`，
  读 `UWorld::IsPaused()`）；塔、控制器、HUD 速度文字、路径组件、三个 TickActor 基类都改成用它（控制器原来那个
  `IsGamePaused()` 包装已删，调用点直接写 `GeWorld::IsPaused(this)`）。

**12.22 收尾（用户实测通过）**
- 暂停 / 2 倍速（联网）、基地受击闪红 + 镜头震屏、失败后重开一局均实测通过。
- 试过把 HUD 速度文字改成服务器 `ClientSetTimeControl`（Client RPC）推送、不轮询：实测不实时、还影响了暂停，
  已回退成 `NativeTick` 里比对引擎 `WorldSettings` 状态（不依赖新 RPC 反射）；`bSpeedTextCached` 也删了，
  `CachedSpeed` 初值 `-1` 当「首帧必刷」标记。

**待做（用户侧）**
- P4：提交 `BP_Widget_GameMain`（新增 `SpeedText` 控件）
- 源码改动（回退到 Tick 比对 + `bSpeedTextCached` 简化）已暂存未提交

**怎么验（用户已实测通过）**
- F9 暂停：敌人 / 波次倒计时 / 被动收入 / 卡牌冷却全停，HUD 显示「已暂停（1x）」；再按 F9 恢复。
- 暂停中按 F2：HUD 立刻在「已暂停（1x）」/「已暂停（2x）」之间切；恢复后按这个倍速跑。
- F2 切 2x：HUD 显示「速度 2x」，敌人 / 子弹 / 倒计时 / 冷却一起变快；再按回 1x。
- 按 5 扣基地血：基地血文本闪红 + `-5` + 镜头轻震；扣到 0 → 失败面板 → 再来一局 → 基地满血、金币 / 卡牌 / 波次 / 场上清零，
  速度回 1x 且未暂停。
- 联机（Play As Client / Listen Server）：任一端按 F9 / F2，两端世界一起暂停 / 变快；暂停时客户端按 F9 / F2 也能生效。

### 12.23 进度（地面材质 + 卡牌图标 + 射程圈 + GeGameSettings）

**地面 / 路 / 台子材质（只动 Content 资产，代码没动）**
- 新建 3 个材质（`/Game/_Blueprints/Materials/Environment/`，12.23 晚用户按用途整理过目录：Build / Environment / Hit），
  贴图全用工程现成的 `AutoMaterial_Vol1` 4K 贴图，没另找外部资源：
  - `M_TD_Ground`（草地，UV×20，接 Diff / Normal / Roughness）→ TDMap 的 `Floor`；
  - `M_TD_Road`（泥地，UV×2）→ 27 块 `Graybox/Road` 路砖（原来是 `WorldGridMaterial`）；
  - `M_TD_Platform`（岩石，UV×2）→ `TDBuildPlatform`（原来是默认格子材质，12.23 晚地图里已有 11 个台子）。
- 踩坑：粗糙度贴图是 sRGB 压缩，采样节点写成 `SAMPLERTYPE_LINEAR_COLOR` 会编不过
  （`Sampler type is Linear Color, should be Color`，整材质退默认）；保持默认 `SAMPLERTYPE_COLOR`、接 `R` 就行。
- 材质只做 Diff / Normal / Roughness 三张图，没加混合/湿度之类；要更花哨改这三个材质即可。
- 台子材质改在关卡 Actor 上（`TDBuildPlatform` 构造里还是引擎 Cube 默认材质），新摆一台要手动套 `M_TD_Platform`。

**卡牌图标进 HUD**
- 12.07 记的「6 张卡牌图标」在 `Content/` 里没找到（`DT_Card.Icon` 原来是三个引擎占位图：`AICON-Green` / `AICON-Red` / `Anchor`）；
  先拿 `FlexibleCombatSystem` 现成的技能图标顶上：单体 `T_LightningBolt`、减速 `T_Frostbolt`、溅射 `T_Fireball`，
  换图只改 `DT_Card` 的 `Icon` 列。
- `UTDWidgetCardEntry`：新增 `BindWidget` 的 `UCommonLazyImage* CardIconImage`，挂在 WBP 的 `InfoBox`（VerticalBox）最上面
  （40×40、不挡点击）；`RefreshDisplay` → `RefreshIcon` 按 `DT_Card.Icon` 刷图，没填图就 Collapsed（不留空白）。
- WBP 树是编辑器 Python 改的：`unreal.new_object(CommonLazyImage, outer=WidgetTree)` + `InfoBox.add_child_to_vertical_box`
  重排顺序 + `compile_blueprint`（`UPanelWidget::Slots` 没暴露，只能先摘掉两个子控件再加回）。
- 新 UPROPERTY 是反射变更，Live Coding 挂不上，要完整重编并重开编辑器。
- 坑：`UImage::SetBrushSize` 在 5.4 已废弃，用 `SetDesiredSizeOverride`（否则 C4996 警告）。
- 待 PIE 实测：三张卡格子能看到 40px 图标，冷却遮罩 / 置灰对它同样生效。

**选中塔显示攻击范围（12.23 追加）**
- 不是 debug 圈：新建材质 `M_TD_RangeRing`（Translucent + Unlit，UV 径向算圆环：环带 alpha≈0.9、圈内淡填充 0.08，
  青色 0.35/0.9/1.0），铺在 `/Engine/BasicShapes/Plane` 上贴地显示。
- `ATDTowerBase`：构造函数里 `CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangeIndicator"))`，`UPROPERTY(VisibleAnywhere)`
  成员（同 `WeaponMesh` 的写法）；引擎 `Plane` + `M_TD_RangeRing` 用 `ConstructorHelpers::FObjectFinder` 硬引用（顺带保证 cook 打包带上），
  构造里默认隐藏。`SetRangeIndicatorVisible(bool)` 由控制器在 `SetSelectedTower` 里切，显示时按 `GetAttackRange()` 刷一次半径，
  之后不轮询：只有属性变化（`GetGameplayAttributeValueChangeDelegate(AttackRange)`，升级 / GE / 客户端复制都会触发）
  在可见时调 `UpdateRangeIndicator()`；铺在网格平面 +12cm（路面顶 10 之上）。
- 圈是本地表现，不复制；选中只在本地控制器发生，服务器 / 客户端各显各的。
- **坑**：`RangeIndicator` 的 bounds 会把 `GetComponentsBoundingBox(true)` 撑到整个射程 → 点塔会误选，改成
  `ATDTowerBase::GetSelectionBounds()` 并剔掉 `RangeIndicator`。
- 旧的 `bDrawDebugRange` / `DrawDebugRange()` 调试圆圈已删（和材质圈重复，`DrawDebugHelpers.h` 一并去掉）。

**通用设置 GeGameSettings（12.23 追加）**
- 新建 `Plugins/GeniuxyCommon/.../Public/Settings/GeGameSettings.h`：`UGeGameSettings : UDeveloperSettings`
  （Project Settings → Game → Ge Game），配置项 `bEnableDebugPrint`（Category "Debug"，默认 false），
  配置写在 `Config/DefaultGame.ini` 的 `[/Script/GeniuxyCommon.GeGameSettings]`。
- `Debug::IsEnabled()` 从 `constexpr` 改成运行时判断：`bEnableDebugPrint` 打开且 `WITH_EDITOR` 才输出
  （打包版恒不输出，编辑器里默认也是关的）；`GeDebugHelper.h` 里 4 处 `if constexpr (IsEnabled())` 一并改成 `if (IsEnabled())`。
- `GeniuxyCommon.Build.cs` 把 `DeveloperSettings` 从 private 提到 public（`GeDebugHelper.h` 公共头带了 `GeGameSettings.h`，
  下游 include 它的模块都要拿到 DeveloperSettings 的 include path）。
- `GeGameSettings` 是新 UCLASS，反射变更 → 要完整重编并重开编辑器。

**收尾清理（12.23）**
- `UTDCommonUserWidgetBase` 只保留控制器 / PlayerState / GameState 三个共享源；`BoundCardDeck` 与 `GetCardDeck()` 只有 HUD 用，
  挪到 `UTDWidgetGameMain`，跟着 `OnControllerSourceChanged` 一起绑。
- HUD 不再另存 `CardItems`：条目对象交给 `CardList` 持有，重建用 `SetListItems`，刷新用 `CardList->GetListItems()`；
  卡牌图标也进 `UTDCardEntryData` 快照（`Icon` / `GetIcon()`），格子不再回头查卡表。
- 删掉旧的 `bDrawDebugRange` / `DrawDebugRange()` 调试圈；射程圈只在显示时和 AttackRange 属性变化委托里刷新
  （不再挂 `HandleActorTagChanged` / `SnapToCell`）；`Debug::IsEnabled()` 收成一行。

**12.23 怎么验（待 PIE 实测）**
- 进 TDMap：地面是草地、路砖是泥地、台上是岩石（不再是灰格）。
- HUD 三张卡格子显示图标（单体闪电 / 减速冰霜 / 溅射火球），冷却遮罩 / 置灰对图标同样生效。
- 点自己的塔 → 地面出现青色圆环，半径 = 攻击范围；升级后圈跟着变大；点空处 / Esc / 右键 / 进放置模式 / 卖出 /
  结算清空时消失；别人的塔点不中也不能选（`GetSelectionBounds` 剔掉了射程圈）。
- 调试输出：Project Settings → Game → Ge Game 勾 `bEnableDebugPrint` 后 `Debug::Print` 才上屏 + 进日志
  （默认关，打包版恒不输出）。

**待做（用户侧）**
- P4：新材质 `Environment/M_TD_Ground` / `Environment/M_TD_Road` / `Environment/M_TD_Platform` / `M_TD_RangeRing`、修改的 `DT_Card`、`Maps/TDMap`、`BP_Button_CardEntry`
- 源码已提交（`66c0a2f` 点击塔显示范围 + 调试开关；`Config/DefaultGame.ini` 里 `bEnableDebugPrint` 的值按需改）

**明天第一条（12.24）**
- ① 敌人动画蓝图：走 / 跑 / 受击 / 死亡（复用 ParagonMinions 现有动画包）
- ② 特效：炮口、命中、死亡、溅射

### 12.24 进度（敌人动画实例：走 / 待机 / 攻击 / 受击 / 死亡）

**做法：不走动画蓝图资产，状态机 + 序列求值都在 C++（12.24 收口成通用基类 `UGeAnimInstanceSimpleBase`，GeniuxyAnimation）**
- 原因：ParagonMinions 只有纯美术、没有 ABP；5.4 的 Python 建不了 AnimGraph，做 ABP 资产成本高；
  敌人位移不走 CharacterMovement，`UGeAnimInstanceBase` 读到的速度恒为 0（这条在 12.18 后补里就记着）。
- **通用基类**：`GeAnimInstanceSimpleBase`（`GeniuxyAnimation/.../Animations/Instances/`）—— 纯 C++ 的动画状态机，不建 ABP 也能用；
  自建 `FAnimInstanceProxy` 子类覆盖 `Evaluate`（无图节点，直接 `UAnimSequenceBase::GetAnimationPose` 求 pose，切段时旧段冻结在切走那帧、按过渡时长 `BlendTwoPosesTogether` 混过去）
  和 `Update`（自建求值没有资产播放器节点，引擎不收 AnimNotify —— 这里按本帧跨过的时间区间 `GetAnimNotifies` + `AddAnimNotifies` 手动入队）。
  子类只填两张表：`BuildAnimationStates`（状态名 → `UAnimSequenceBase*`（序列 / 复合 / 蒙太奇）、`bLoop`、`PlayRate`、`BlendTime`；资产由子类自己加载好塞进来）
  和 `BuildAnimationTransitions`（`{TargetState, Condition}` 数组，顺序即优先级，条件每帧在**游戏线程**判，可安全读 Actor / 属性）。
  其余可覆盖：`GetInitialStateName`（默认第一项）、`UpdateStateInputs`（每帧先缓存输入）、`ShouldRestartCurrentState`（本帧把当前状态从头重播，例如受击再中一发）、
  `GetStatePlayRate`（按运行时数据给某状态动态调速，如按移速缩放步频）、`GetDefaultBlendTime`（默认 0.15s，状态可单独配 BlendTime）；
  另有两个静态小工具 `AddState` / `AddTransition`（空资产 / 空条件不加），子类 BuildAnimationStates 里直接调。
  **BuildAnimationStates 只在初始化时调一次**：传进去的动画必须保证已经加载好（`Get()` 非空），指针为空就当这个状态没配、之后资产到了也不会补
  （敌人就是靠属主异步拉齐后才 `SetAnimInstanceClass` 来保证这个顺序的）。
  线程：`NativeUpdateAnimation`（游戏线程）判条件定"想要的状态" → `NativeThreadSafeUpdateAnimation`（动画线程）切段 / 推进时间 / 记本帧通知区间 → 代理 `Evaluate` / `Update`。
  推进量 = 时间 × 段播放速率 × 序列自带 `RateScale`（资产里改 Play Rate 生效）；additive 序列基类统一挡掉（打橙色 `AnimSimple.Additive` 警告）；
  蒙太奇（AM）在引擎里调 `GetAnimationPose` 是 `check(false)`，基类改成直接求它第一个 Slot 的 `AnimTrack`（单段简单蒙太奇够用，多 Section 分支不支持）。
- `UTDEnemyAnimInstance` 现在只是薄子类：`Idle / Move / Attack / Hit / Death` 五个状态 + 五条优先级条件（死亡 > 受击 > 攻击 > 移动 > 待机），
  `GetStatePlayRate` 里给 `Move` 按 `实际移速 / 基础移速` 缩放步频；`GeniuxyTD` 的 Build.cs / uplugin 加了 `GeniuxyAnimation` 依赖。
- 状态优先级：死亡 > 受击 > 到点攻击 > 移动 > 待机。
  - 移动段播放速率 = `当前移速 / 基础移速`（基础值读属性集 `GetBaseMoveSpeed()`，即 `DT_EnemyBaseStats` 的 `BaseMoveSpeed`；夹 0.1–3 倍）：减速塔下步频跟着慢，不滑步；
  动画本身的快慢调**序列资产里的 RateScale**（`AdvanceDelta = DeltaSeconds × 段播放速率 × 序列->RateScale`，原生求值里漏乘过 RateScale 会让资产里改 Play Rate 不生效——已补上），敌人表里不再放什么系数 / 基准速度列；
  - **攻击 = 服务器复制的攻击状态 + 动画上的 AnimNotify 扣血**（12.24 追加，原先是 `Attacking` 状态一直循环攻击动作）：
    `ATDEnemyBase` 加复制属性 `bAttackSwinging`（冷却到点置真、按攻击动画时长 `AttackSwingRemaining` 到期置假）；
    动画实例只跟着状态走：`Attacking` 且 `IsAttackSwinging()` → `Attack` 段播一次 `AttackAnimation`（一次性），
    状态清掉 → 回 `IdleAnimation` 等下一发。**不要在动画实例里自己用 `AttackInterval` 算冷却**（试过：客户端那份和服务器节奏会错开）；
    **扣血改由攻击动画上的 `UAN_AttackBase`（`Animations/AnimNotifies/AN_AttackBase.h`）负责**：服务器不再在冷却到点直接扣，
    而是在冷却到点把 `bAttackSwinging` 置真让攻击动作播起来，动画播到 Notify 那一帧才 `ApplyBaseDamageOnce()` —— 伤害 / 屏抖和挥击对齐，
    位置由美术/你在 AnimSequence 里拖 Notify 定。AnimSequence 可以直接加 AnimNotify，不需要 Montage；
    自建求值没有资产播放器节点、引擎不会自己收通知：代理 `Update` 里按本帧跨过的时间区间 `GetAnimNotifies` + `AddAnimNotifies` 手动塞进通知队列；
    服务器侧 `GetMesh()->VisibilityBasedAnimTickOption = AlwaysTickPose`（服务器没渲染，不 Tick 动画 Notify 永远不会触发）；
    受击打断挥击时 Tick 会把 `bAttackSwinging` 清掉，免得恢复后再播一遍重复触发 Notify；
    攻击动作只有「动画在、伤害 > 0」才起（`AttackAnimation` 为空 / 伤害 0 就只待机，不空挥手、也不走 Tick 直接扣的兜底）；
    `ApplyBaseDamageOnce()` 改回 `void`（自爆 / Notify 两个调用点都不看返回值）；
    攻击间隔 > 动画长度时两发之间有完整待机段（小兵 2.5s 间隔 / `Attack_A` 1.0s → 打一下 → 待机 1.5s）；
  - 过渡时长：攻击 ↔ 待机之间用 `AttackBlendDuration = 0.35s`（原先全局 0.15s 太快），受击 / 死亡 / 移动仍用 `BlendDuration = 0.15s`；
  - 受击 / 死亡是一次性段，播到末尾定住（`FAnimationRuntime::AdvanceTime` 不循环就夹在末帧）；重复中僵直从头再播；
  - 飞行兵没有移动动画，移动时回落到待机（悬停）。
- `FTDEnemyDef` 新增 5 列：`IdleAnimation` / `AttackAnimation` / `HitAnimation` / `DeathAnimation`（`TSoftObjectPtr<UAnimSequenceBase>`）
  + `DeathHoldTime`（死亡动画播完后再留多久尸体，默认 2s）；
  `MoveAnimation` 也统一成 `TSoftObjectPtr<UAnimSequenceBase>`（以前是 `UAnimationAsset`，为老的 `PlayAnimation` 兜底留的，现在不需要 Cast 了）。
  表里配了任何一段动画 → `ATDEnemyBase::ApplyEnemyAppearance` 改挂 `UTDEnemyAnimInstance`；一段都没配就停在网格默认姿势（旧的 `PlayAnimation` 单节点兜底分支已删：它只在「所有动画都为空」时走，那时 `MoveAnimation` 也为空，永远走不到）。
- **动画资产异步加载（参考 `ASdCharacterBase::BeginPlay` 的 StreamableManager 套路）**：网格 / 材质还是同步（外观那一步），
  五段动画改由 `ATDEnemyBase::RequestEnemyAnimationLoad` 走软引用：已在内存（同类怪第二次起）直接挂 `UTDEnemyAnimInstance`；
  没加载就 `UAssetManager::GetStreamableManager().RequestAsyncLoad`，回调直接绑 `ApplyEnemyAnimInstance`（不再单独包一层回调）
  （`FStreamableDelegate::CreateUObject` 绑定敌人自己，敌人没了回调自动作废；单次约 1 帧 + 流式加载）。
  加载期间先 `GetMesh()->SetVisibility(false)` 藏住网格（没 AnimInstance 会露骨架 T-Pose），挂上时 `SetVisibility(true)`。
  `UTDEnemyAnimInstance::LoadAnimationAssets` 和 `ResolveDeathDuration` 都改成 `Get()`（不再 `LoadSynchronous()` / 不读盘）。
  **坑**：`TSoftObjectPtr::IsValid()` 只有已加载才 true —— 「表里配没配」要用 `IsNull()`，「要不要发起异步加载」才用 `!IsValid()`。
- **死亡表现要留尸体**：`ETDEnemyState` 加 `Dead`；`OnDeath` 里 `SetEnemyState(Dead)` + `SetLifeSpan(死亡动画长度 + DeathHoldTime)`
  （没配死亡动画仍立即 `Destroy`）。死亡的这段时间里：`GetEffectiveMoveSpeed` 归零（推进 / 飞行停步）、
  `Tick` 与 `HandleArrived` 拦死人不打基地 / 不自爆；塔的 `FindTarget` / `ValidateCurrentTarget` 跳过 `Ge.Stats.Dead`（尸体不再被锁定、不浪费弹）。
  客户端靠复制的 `EnemyState == Dead` 切死亡动画（比 `Ge.Stats.Dead` 标签复制稳）。
- **受击会"消失一下"的原因（12.24 修）**：Paragon 的 HitReact 原本是 additive 动画（`AAT_LocalSpaceBase`，基准是它自己的某一帧），
  对 additive 序列调 `GetAnimationPose` 出来的是「相对基准的偏移量」（旋转≈单位、位移≈0）不是完整 pose，当全身姿势用整只怪就塌没了。
  处理：12 个 HitReact（Melee / Ranged / Prime_Helix 的四个方向）的 `Additive Anim Type` 全部改成 `No Additive` 并存盘
  （`Saved/Scripts/td_hitreact_no_additive.py`；用户先清了 Base Pose，脚本再补成 No Additive，不然只是"RefPoseSeq 为空"的半残状态）；
  代码里的守卫统一在基类 `UGeAnimInstanceSimpleBase::NativeInitializeAnimation`：遇到 additive 序列打橙色警告（`AnimSimple.Additive`）并当没配，
  以后再配到 additive 也只会不播、不会塌。**不做 additive 叠加层**：受击时僵直停步，全身受击动作本来就是对的；
  以后想做"边走边挨打"再在 `Evaluate` 里加 `AccumulateAdditivePose`。
- 资产（命令脚本 `Saved/Scripts/td_enemy_anim_assets.py` 填的表，骨架已校验一致）：
  - Minion（Melee / Core 骨架）：待机 `Melee/NonCombat_Idle`、攻击 `Melee/Attack_A`、受击 `Melee/HitReact_Front`、死亡 `Melee/Death_A`；
  - Fast（Ranged / Core 骨架）：待机 `Ranged/Idle_NonCombat_A`、攻击 `Ranged/Fire_A`、受击 `Ranged/HitReact_Front_A`、死亡 `Ranged/Death_Front_A`；
  - Flying（Prime_Helix 自己的骨架）：移动留空（悬停用待机）、待机 `Prime_Helix/Animations/Idle`、攻击 `Primary_Fire`、受击 `Hitreact_Fwd`、死亡 `Death`。

**12.24 怎么验（待 PIE 实测）**
- 三种怪移动时播走 / 跑（不再单节点循环）；到终点先立刻挥一刀、播完回待机，之后按 `AttackInterval` 周期打（攻速 2.5s 时能明显看到待机段），飞行兵悬停播待机。
- 攻击动作**播到 `AN_AttackBase` 那一帧**才扣基地血 / 屏抖（三个攻击动画必须各挂一个 Notify，没挂就只挥手不扣血；对齐位置在 AnimSequence 里拖 Notify）。
- 被单体 / 溅射塔打中（僵直）瞬间播受击（不再消失一下）；被击杀后尸体播完死亡动画、再停 `DeathHoldTime` 秒（默认 2s）才消失，这期间塔不朝尸体开火。
- 死亡后的停留时间要调就改 `DT_Actor_Enemy` 的 `DeathHoldTime`（0 = 动画播完立刻消失），改表即可、不用重编。
- 减速塔打中后步频明显变慢（播放速率 = 当前移速 / 属性表 `BaseMoveSpeed`）；动画本身快慢要调就改序列的 `RateScale`（原生求值已乘上它，`AttackSwingRemaining` 也按 `长度 / RateScale` 算）。
- 联机（Play As Client）：客户端也能看到死亡动画、受击、攻击段（状态 / `bAttackSwinging` 攻击状态 / 移速都走属性复制）。

**12.24 收尾（① 敌人动画状态机：完成，代码已提交 `4043516` / `ddef204` 等）**
- 代码定稿：`UGeAnimInstanceSimpleBase`（`Plugins/GeniuxyAnimation/.../Animations/Instances/`，通用纯 C++ 状态机基类，不建 ABP；`BuildAnimationStates` + `BuildAnimationTransitions` 两张表 + `AddState` / `AddTransition` 静态工具；`GetStatePlayRate` / `ShouldRestartCurrentState` / `GetDefaultBlendTime` 钩子；`BuildAnimationStates` 只初始化调一次，传进来的动画必须已加载好）+ `UTDEnemyAnimInstance`（只声明 Idle/Move/Attack/Hit/Death 五状态 + 优先级条件）；
  `UAN_AttackBase`（`Animations/AnimNotifies/`）攻击动画 Notify 扣血；`ATDEnemyBase` 复制 `bAttackSwinging` + 服务器 `AttackSwingRemaining` 倒计时、`GetBaseMoveSpeed()`；`FTDEnemyDef::MoveAnimation` 统一成 `UAnimSequenceBase`（`MoveAnimationPlayRateScale` 已删，序列 `RateScale` 生效）；`GeniuxyTD` 依赖 `GeniuxyAnimation`。
- 踩坑（12.24 收尾后的回归）：拆成条件表时丢了「`Attacking` 且不在挥击 → 待机」那一档，到点后 `EnemyState` 变了但属性集的移速还是 300，
  无条件落到 `Move` → 走到基地后原地播走路动画；修法：`Move` 条件限定 `EnemyState == Moving`（其它状态不成立就落到最后的 `Idle`）。
- 遗留（用户侧）：
  - 重启编辑器（反射变更已提交，若还没重开）
  - 给三个攻击动画各拖一个 `TD Enemy Base Attack`（`AN_AttackBase`）的 AnimNotify 到挥击那一帧：`Melee/Attack_A`、`Ranged/Fire_A`、`Prime_Helix/Primary_Fire`
  - P4：提交修改的 `/Game/_Blueprints/Data/ActorDefs/DT_Actor_Enemy` + 12 个 HitReact（No Additive）+ 上面三个加了 Notify 的攻击动画；重开编辑器后确认 `DT_Actor_Enemy` 的 `MoveAnimation` 列还在（类型换成了 `UAnimSequenceBase`）
- 记着的欠账：塔的攻击动画、建造规则「格子默认可建」都记在第九节（demo 收尾后做）；12.24 ② 特效已在本节下半补齐并验收。

**明天第一条（12.25）**
- 按 12.25 计划做音效 + 手感（命中停顿 / 轻微震屏 / 伤害飘字）

### 12.24 进度（② 特效：炮口 / 命中 / 溅射 / 死亡 / 自爆）—— 完成（12.25 收尾确认）

**做法：`GameplayCue.TD.*` 五个 cue + 原生 Notify 播 ParagonMinions 现成的 Cascade 粒子（不建新资产）**
- tag 在 `TDTags`：`TD_Cue_Shoot / Impact / Splash / Death / Explode`（`GameplayCue.TD.*`），`GeniuxyTD::StartupModule` 里 `RegisterNativeNotify` 登记。
- Notify 在 `Cues/TDGameplayCue_Combat`（`UTDGameplayCue_Combat.h/.cpp`）：基类 `UTDGameplayCue_ParticleBase` 的 `OnExecute` 用 `UGameplayStatics::SpawnEmitterAtLocation` 在 cue 位置播 `UParticleSystem`（`LocationOffset` / `bFaceNormal` 用 cue 的 Normal 朝向 / `bScaleFromMagnitude` 按 `RawMagnitude` 等比例、`MagnitudeScaleRadius` 默认 250 → 1 倍；没配粒子退回基类调试球）。五个子类构造函数里 `FObjectFinder` 指粒子：
  - 炮口 `P_MinionMuzzle`（`ParagonMinions/FX/Particles/Minions/Shared`）
  - 命中 `P_Minion_Melee_Impact`（同上，GPU Sprite）
  - 溅射 `P_Dragon_Fireball_WorldImpact`（`.../Minions/Dragon/FX`，火球落地爆裂；`bScaleFromMagnitude` 按 `SplashRadius` 缩放）
  - 死亡 `P_Death_Default`（`.../SharedGameplay/States/Death/FX`，GPU Sprite，`LocationOffset` Z+60 抬到胸口）
  - 自爆 `P_Death_Dir_Blast`（同上目录，GPU Sprite 橙色爆裂）
- **踩坑：Cascade 粒子不吃组件缩放**：原来溅射用的 `P_PH_Shockwave_V2`（Prime_Helix 冲击波）画面用**本地空间网格发射器**，实测同一个 PSC 以 scale 1 和 0.1 生成出来画面一样大（组件缩放对网格发射器无效，GPU Sprite 发射器才吃 `LocalToWorldScale`）；所以 `TD.CueVfxScale` / `SplashRadius` 对它没反应。挑特效资产时别用网格发射器的，或在编辑器里 spawn 两个不同 scale 的 PSC 对比确认。
- 播放点：`TDProjectileBase::BeginPlay` 发 `TD_Cue_Shoot`（本地两端各播）；`PlayImpactCue` 用虚函数 `GetImpactCueTag()`（默认 `TD_Cue_Impact`，`TDSplashProjectile` 覆写成 `TD_Cue_Splash`，`GetImpactCueMagnitude()` 传 `SplashRadius` 供缩放）；`ATDEnemyBase::OnDeath` 借敌人自己的 ASC `NetMulticast_PlayLocalCue(TD_Cue_Death)` 广播给所有客户端；自爆分支（`HandleArrived`）播 `TD_Cue_Explode`（半径 250）——注意要延迟一帧销毁（`SetLifeSpan(0.1f)` + 藏网格），同帧 `Destroy()` 会把排队的 `NetMulticast` 丢掉、客户端看不到；服务器端 `GetMesh()->VisibilityBasedAnimTickOption = AlwaysTickPose` 仍要留着（攻击动画 Notify 扣血）。
- 旧的 `Ge_Cue_Debug_Shoot/_DebugImpact` 留着当兜底；换美术改 `TDGameplayCue_Combat.cpp` 构造函数里的 `FObjectFinder` 路径即可（要 Niagara 就换 `UNiagaraFunctionLibrary::SpawnSystemAtLocation`，`NiagaraSystemFactoryNew` 只能建空系统、Python 搭不了发射器图）。
- 调试：`TD.CueVfxScale`（全局粒子倍率，立刻生效）、`TD.SplashRadius`（临时覆盖溅射半径：伤害范围/调试球/冲击波缩放一起变）、`Ge.CueDebugDraw 1/0`（GameplayCue 基类调试球总开关，默认关；`UGeGameplayCueNotify_Static` 只留这个 CVar 控制调试球，不再有类上的 `bDrawDebugShape`）。朝向统一走 `Parameters.Normal`：`UGeAbilitySystemComponent::NetMulticast_PlayLocalCue` 加了 `FVector Normal` 形参（透传到 `MakeParams` 第 4 参，零向量 = 不转）；自爆分支传 `-GetActorForwardVector()`（`P_Death_Dir_Blast` 喷射方向和本地 +X 相反，传身后方向正好朝来路喷），命中广播也带 `-MoveDir`；cue 侧只有 `bFaceNormal` + `bFaceOppositeNormal`（面向 Normal 反方向，水平翻 180°；自爆开了它，因为该资产喷射方向与本地 +X 相反），`bFaceTargetBackward` 已删。
- 验收：用户 12-25 实测五类特效 OK（炮口 / 命中 / 溅射 / 死亡 / 自爆），2 倍速下相机平移与视角不再加速（`ATDCameraPawn` 用 `DeltaRealTimeSeconds`）；`SHoverTowerCursor` 已迁到 `GeniuxyCommon/Widgets/Cursors/GeSelectableCursor`（`SGeSelectableCursor`）。源码已提交（`742bb1a` / `56f37f2` / `25afab1` 等），最后 `bFaceOppositeNormal` 的改动已暂存待提交。

### 12.25 进度（音效 + 伤害飘字 + 清场顿帧 + 顺手修）—— 完成（用户 12-25 实测通过）

**音效：5 个占位音效自己合成 + 统一走 `TDSound`**
- 5 个占位音效用脚本合成（`Saved/Scripts/td_gen_audio.py`，纯 numpy 合成、无版权问题），WAV 在 `Saved/AudioSrc/`，
  用 `Saved/Scripts/td_import_audio.py` 走编辑器 commandlet 导成 SoundWave：`/Game/_Blueprints/Audio/TD/SW_TD_Place|Shoot|Hit|Death|WaveStart`
  （5 个 uasset，在 `Content` 下、P4V 记得 add）。
- 5 个资产的硬引用挂在 `UTDGameSettings` 的 CDO 上（`Private/DeveloperSettings/TDGameSettings.cpp` 里 `FObjectFinder` 填默认值、
  路径写死成 `/Game/_Blueprints/Audio/TD/SW_TD_*`；UObject 指针不能带 `Config`，所以不落 ini）：换音效同名覆盖资产或改 `.cpp` 路径。
- 播放统一走 `TDSound::Play2D / PlayAtLocation`（`Public/Utils/TDSoundHelper.h`）：专用服务器跳过、音高 ±4% 随机、缺资产只报一次橙色屏消息。
- 接入点：炮口 / 命中 / 溅射 / 死亡 / 自爆就在现有 `UTDGameplayCue_ParticleBase::OnExecute` 里顺带播（和粒子同一个落点 / 朝向，
  子类构造函数填 `SoundId`；溅射复用命中音降调、自爆复用死亡音降调）；落塔在 `ATDTowerBase::BeginPlay`（`bGhost` 不算，服务器 / 客户端各播各的）；
  开波在 `ATDGameStateBase::PlayWaveStartSoundIfNeeded()`（服务器走 `SyncWaveInfoOnServer`、客户端走 `OnRep_WaveInfo`，波号变了才播，重开回 0 清记录）。
- 占位音没配衰减，实际全屏可闻（俯视 demo 够用）；要空间感就在 SoundWave 里加 Attenuation。

**伤害飘字：`UTDWidgetDamageNumber`（纯 C++ UUserWidget，不建 WBP）**
- 触发在 `ATDEnemyBase::HandleHealthChanged`：绑属性集的 Health 变化委托（绑定在 `ATDEnemyBase::BindGASChangeDelegates`、解绑在 `UnBindGASChangeDelegates`，
  由 `AGeCharacterBase::BeginPlay / EndPlay` 调；那时还没 `InitAbilityActorInfo`，但加委托不依赖 ActorInfo），`OldValue - NewValue` = 实际扣血（含护甲减伤，Overkill 按真扣掉的算）；
  服务器改属性时触发，客户端靠属性复制触发同一个委托 → 两端各弹各的、**不发 RPC**；出生满血 / 回血（上涨）不弹。
- 位置 = 敌人头顶（胶囊半高 + 30cm），每帧重投影（镜头动 / 目标动都跟着），0.75s 内上飘 90cm、后半程淡出，±18px 水平随机偏移防多目标叠字；
  引擎默认字体黄色粗体 22（`-12`），`HitTestInvisible` 不挡点击；专用服务器 / 没有本地 PC 直接跳过。
- 坐标走 `UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition`（UMG 视口本地坐标），别拿 `ProjectWorldLocationToScreen` 的像素坐标直塞 `SetPositionInViewport`：
  PIE 里按 F11 切全屏后 DPI 缩放变了，像素直塞的飘字会整体偏（12-25 实测修）。

**12-25 修：追踪弹的目标死了以后到处乱飞**
- 原因：目标死亡后有 `DeathHoldTime`（2s）+ 死亡动画那段尸体停留期，Actor 还在 → `ATDProjectileBase::UpdateDirection` 的
  `Target.IsValid()` 仍为真，继续朝尸体掰方向；但尸体被 `CanHit` 的 `Ge.Stats.Dead` 挡掉打不中（Sweep 直接穿过去），
  子弹飞到尸体位置后 `ToTarget` 反向 → 每帧掉头，绕着尸体来回抖到 `MaxLifeSeconds`（10s）才消失。
- 改法：`UpdateDirection` 里不再只看 `Target.IsValid()`，改用 `IsDamageableEnemy(Target.Get())` 判目标还活不活着；
  目标死了 / 没了就把 `Target` 清成空 → 不再追踪、转直线飞（`CanHit` / `ShouldStopOnHit` 里「没目标 = 直线弹，撞到谁算谁」本来就有，路子是现成的）。
- 若想「目标没了就直接消失」：把 `Target = nullptr;` 换成 `Destroy();` 就行（一行的事）。

**清场顿帧（用户 12-25 追加：不打命中顿帧，改成「存活敌人清空」时顿一下）**
- 触发在 `UTDWaveSubsystem::FinishCurrentWave` 的「还有下一波」分支：一波清完、进波间等待那一刻调
  `ATDGameMode::PlayClearHitStopOnServer()`（最后一波清完直接结算，不顿；调试刷怪打光不算清场）。
- 做法：压 `WorldSettings->SetTimeDilation`（和 F2 倍速、暂停同一条复制通道），客户端跟着一起顿；
  恢复用 `FTSTicker` 按真实时间计时（世界变慢时 TimerManager / Tick 的 DeltaSeconds 也跟着变小，不能拿来计时）。
- 倍速 / 暂停 / 重开 / 结算的兼容：GameMode 另记 `BaseGameSpeed`（玩家选的倍速），顿帧中按 F2 只改它就等顿帧结束一起生效；
  暂停中不顿；`ResetTimeControlOnServer`（结束 / 重开）会作废顿帧并把膨胀写回 1x。
  顿帧回调存 `ClearHitStopTickerHandle`（`FTSTicker::FDelegateHandle`）：再触发顿帧 / Reset 前先 `RemoveTicker` 摘掉旧回调，
  免得旧回调到点把新顿帧提前结束或事后覆盖膨胀（原来用自增序号作废旧回调，改成句柄更直白）。
- 数值在 `UTDGameSettings` → Simulation：`ClearHitStopTimeDilation = 0.05`（世界慢 20 倍）、
  `ClearHitStopSeconds = 1.0`（真实秒，实测定稿；设 0 = 关闭）。顿帧期间相机平移 / 暂停键这些跑真实时间的输入不受影响。
- 没做的：命中顿帧（仓库里也没有全局顿帧，现有的是 12.19 的受击僵直 `UGE_Stagger`，0.2s 停步 + 受击动画 + 闪红）；
  轻微震屏按用户决定不做（基地受击的镜头震屏是 12.22 已有的，没动）。
- 另有：`TDTagHelper` 挪到 `GeniuxyGAS` 并改名 `GeTagHelper`（分层；调用方 4 处 + `AGENTS.md` 已同步）。

**12.25 收尾（用户 12-25 实测通过，已提交 `cf4c0b3` / `841ddc0` / `b93ab04` / `c8d90b3` / `1c7ca75` 等）**
- 音效：5 个占位音 + 炮口 / 命中 / 溅射 / 死亡 / 自爆 / 落塔 / 开波全部接入；资产在 `Content/_Blueprints/Audio/TD/SW_TD_*.uasset`（P4V 管理，不在 git）。
- 伤害飘字：受击头顶弹 `-X`（服务器 / 客户端各弹各的，不发 RPC）。
- 清场顿帧：波间等待时压 `TimeDilation`（0.05 / 1.0s），F2 倍速 / 暂停 / 重开 / 结算都兼容。
- 顺手修：追踪弹目标死亡后不再绕尸体乱飞（转直线弹）；`TDTagHelper` → `GeniuxyGAS` 的 `GeTagHelper`。
- 没做（按决定）：轻微震屏、命中顿帧；飞行兵「攻击不重复」的改动做过又按要求回退（`Primary_Fire` 2s / 攻击间隔 1s 那事没改代码）。
- 12.25 后补：飘字位置改用视口本地坐标（`ProjectWorldLocationToWidgetPosition`，修 F11 切全屏后偏移）；
  开局相机自动摆到网格中心（`ATDCameraPawn::BeginPlay` → `ATDGridVolume::GetGridCenter()`，服务器挪、随 pawn 复制）。
- 12.25 里程碑「有动画、有特效、有声音」达成。

**明天第一条（12.26）**
- 按 12.26 计划：完整通关测 3 局、列 bug 按优先级修 → 打 Development 包并确认能启动 → 场景拼图收尾。

## 九、以后再做（demo 收尾后）

### 减速空间：进入区域的子弹变慢

需求：一个区域，子弹飞进去速度变慢。**不需要 GE** —— 子弹身上没有 ASC，GE 的价值在「属性 + MMC + 标签 + 叠层」，
这里本质是一个环境系数。三条路按成本排序：

1. **`CustomTimeDilation`（最省，1 行）**：进区域 `Projectile->CustomTimeDilation = 0.3f`，离开设回 1。
   引擎会自动把 Tick 的 `DeltaSeconds` 乘这个系数 → 移动、寿命、动画一起变慢，语义是「子弹时间」。
   副作用：`MaxLifeSeconds` 也按真实时间拉长（区域内活得更久）。适合「就是要时间变慢」。
2. **速度倍率接口（推荐，约 20 行）**：`AGeProjectileBase` 加 `AddSpeedModifier(Source, Multiplier)` /
   `RemoveSpeedModifier(Source)` / `GetEffectiveSpeed()`，`Tick` 用 `GetEffectiveSpeed()` 取代 `ProjectileSpeed`。
   区域用 `BeginOverlap` / `EndOverlap` 维护「区域内的子弹」，进出时 Add/Remove —— 不每帧查询、不挂 ASC。
   只慢速度、寿命不变，也能叠多个区域。
3. **ASC + GE**：只有子弹本来就有 ASC 才划算（复用 `UGE_Slow` / 属性 / 叠层），成本见下一节。

⚠ 前两条都要处理**两端一致**：子弹不复制 Transform，位置是两端各自积分。稳妥做法是服务器决定、复制一个状态位
（`bSlowed` 或聚合倍率），客户端只读 —— 否则客户端子弹和服务器子弹会越走越偏。
**区域如果同时要减速敌人**：敌人有 ASC → 走 GE；子弹走 1/2，同一个区域组件按目标类型分两路即可。

### 子弹带 ASC / 新建 GeniuxyShare 插件（12.12 讨论，结论：先不做）

- **不做**：Common 已经是跨项目共用层，`AGeProjectileBase` 就在 `GeniuxyCommon/.../Actors/`；再开 Share 会出现
  「同一类东西两个家」。真到第二个项目、且需要带 GAS 装配的通用 Actor 时再拆，届时它依赖 GAS、位置在 TD 旁边，
  且**不许回头依赖 TD**（见 AGENTS「插件分层」）。
- **成本**（每颗子弹挂 ASC）：对象/内存几 KB～十几 KB、每次 spawn 一次 `InitAbilityActorInfo`、属性还要一次 init GE、
  短命 UObject 加重 GC；**最大头是复制**：ASC 默认 `ReplicationMode = Full`（引擎 `AbilitySystemComponent.cpp:74`）。
- **什么时候才值得**：子弹要挂持续 GE（冰冻 / 燃烧 / 追踪强化）、会被别人影响（拦截 / 反弹）、同时在场数量可控（几十颗内）。
  不值得：只是改速度 / 伤害系数，或子弹数量大（弹幕、一次散射 20 颗）。
- **真要做的话四条**：① `SetReplicationMode(Minimal)`；② 不 `GiveAbility`、不挂塔 / 敌人的 PA；
  ③ 客户端也要 `InitAbilityActorInfo`；④ 属性初值靠 init GE 或直接 `SetNumericAttributeBase`。
- **先量再改**：PIE 刷 50 颗 → `stat unit` / `stat game` / Insights 看 GC 和 `AbilitySystemComponent::TickComponent`。

### 子弹速度归子弹（12.12 已改，别再往回加）

`ProjectileSpeed` 现在是 `AGeProjectileBase` 上的 `EditDefaultsOnly` 类配置；`FGeProjectileParams` 不再带 `Speed`，
`GA_Shoot` 也没有 `ShootProjectileSpeed`。**发射方不再决定飞多快**：要不同速度就做不同的子弹类（或蓝图子类）。
如果以后要「塔的属性影响弹速」，给 `FGeProjectileParams` 加一个**可选** `Speed`（0 = 用子弹默认值），别给子弹挂 ASC。

### UI Subsystem：把 UI 的创建 / 管理从控制器里搬出来（demo 内容全部完成后、有空再做）

- **现状（欠账）**：UI 控件和控件类都直接记在 `ATDPlayerControllerBase` 上 —— `GameWidget` / `GameWidgetClass`、
  `TowerPanel` / `TowerPanelClass`；每加一块 UI 就往控制器里加一组成员，控制器越来越像 UI 管理器。
- **目标**：做一个 UI 相关的 Subsystem 统管：按配置创建 / 持有 / 显隐控件、UI 之间的开关互斥（塔面板 ↔ 放置 Ghost、
  以后的结算面板 / 暂停菜单等）、重开一局统一清掉；`ATDPlayerControllerBase` 只保留「世界点击 / 选中」这类输入职责，
  不再直接持有各控件类。
- **动手前要定**：Subsystem 放哪一层 —— **`ULocalPlayerSubsystem`** 最贴合（UI 本来就是本地玩家一份，PIE 多客户端各一份），
  `UWorldSubsystem` 不行（服务器也有、只有一个）；控件仍由本地 PlayerController 的 `CreateWidget` 建并挂在它身上，
  Subsystem 只做登记 / 调度 / 生命周期，**不接管各控件自己的数据绑定**；控件类清单放 Subsystem 自己的配置，
  别再往控制器上堆 `T*Class`。
- **时机**：demo 收尾（12.26–12.27 交付）之后有余力再做，不要为了它返工现有 HUD / 塔面板的数据绑定逻辑。

### 塔的攻击动画（12.24 记下，demo 收尾后做）

- **需求**：塔开火（`TryFire` 发 `TriggerFireEventTags` → `GA_Shoot_*` 出弹）时播攻击动画，不再只有 `IdleAnimation` 单节点循环 + 炮管静态网格转头。
- **现状**：`FTDTowerDef` 只有 `IdleAnimation`（`TSoftObjectPtr<UAnimationAsset>`）；`ATDTowerBase::StartIdleAnimation()` 是 `BodyMesh->PlayAnimation(..., true)` 单节点循环，没有状态机 / 动画实例。
  塔身 `WizardSM` 是 `UE4_Mannequin_Skeleton` 骨架，工程现成的 `MagicalAnimSet` / `Frank_RPG_*` 攻击动画可直接用。
- **建议做法**：
  - `FTDTowerDef` / `DT_Actor_Tower` 加 `AttackAnimation`（软引用，加载照 12.24 敌人那套：不在路上同步读盘，能异步就异步）；
  - 触发点放在表现侧：开火时（`TryFire` 发事件的地方 / 已有炮口 cue 的同一个表现点）本地播一次攻击动画，服务器权威的开火判定不动，两端各播各的；
  - 播放用短状态切换（Idle → 攻击一次性播放 → 回 Idle）或给塔复用一个轻量 AnimInstance 状态机，别每发都切 AnimClass、也别把攻击动画塞进 `GA_Shoot_*` 里（能力只算数值与出弹）。
- **时机**：demo 收尾（12.27 交付）之后再做，不在 demo 范围；先留着表列位置，别把 `IdleAnimation` 那套改坏。

### 建造规则：格子默认可建（12.24 记下，demo 收尾后做）

- **需求**：塔不必再建在 `ATDBuildPlatform` 上 —— 只要在网格（`ATDGridVolume`）内、没有被明确标成不可建、且不在敌人路径上就能建。
- **现状**：`ATDGridVolume::CanBuildAt` 的判定顺序是 Blocked（越界 / 路径占格 `PathCells` / 手填 `PreBlockedCells`）→ Occupied → `bRequirePlatformToBuild`（**默认 true**，要求 `HasPlatformAt(Cell)`）；
  `CanBuildAt` 是放置 / 悬停高亮 / 服务器校验的唯一入口（`TDPlayerControllerBase` 里两处都调它），所以只改网格这一处就行。
  高台已经只是「抬高 + 好看」：`GetSurfaceZ` 会回落到网格平面高度，没台子的格子塔就落在网格平面上。
- **改法**：去掉「必须站台子」这条校验（删 `bRequirePlatformToBuild`，或默认改 false 并在关卡里关掉），只保留三条：网格内、不在 Blocked（路径占格 / `PreBlockedCells`）、没被占用（`Occupied`）。
  `PreBlockedCells` 就是「明确指名不可建」的格子清单（地形 / 装饰用），关卡里要按实际地图补齐 —— 11 个台子以外的地面格子放开后全都能建，得先标清楚哪些不许建。
  `ATDBuildPlatform` 不退场，仍然提供高台高度 / 台面观感，只是不再是硬性前提。
- **要顺手确认的**：① 地面格子放塔时 Z 用网格平面高度，别陷进地砖 / 浮空；② 清掉 `bRequirePlatformToBuild` 的注释（`TDGridVolume.h` 里还写着「做陷阱 / 路障塔时用」）；
  ③ 放置 Ghost 的高亮 / 射程圈在「无台子」格子上正常；④ `PreBlockedCells` 现在只能手填，格子多了可以再加编辑器工具刷，但保持它是「明确不可建」的唯一数据源。
- **时机**：demo 收尾（12.27 交付）后做。想先试效果不用改代码：把关卡里 `TDGridVolume` 的 `bRequirePlatformToBuild` 勾掉（默认 true）即可。

## 十、12.12 收尾欠账：代码已就绪，只差配数据

塔 B/C 的代码（溅射弹 / 减速 GE / 三条 `GA_Shoot_*`）和「塔表接管装配」都编过了，**要跑起来还差这些 Content 配置**：

| 位置 | 要配什么 |
| --- | --- |
| `DT_Actor_Tower` | 每座塔一行：`TowerTag`（行键）+ `TowerClass` + 网格 / 材质 / 待机动画 + `BasicGATags`（`Ge.Ability.Shoot.Single` / `.Splash` / `.Slow`）+ `AttackAbilitiesEventTags`（`Ge.Event.Shoot.Single` / `.Splash` / `.Slow`，要和能力表那行的 `TriggerEventTag` 一致） |
| 塔蓝图（父类 `ATDMageTower`） | 可以三座塔共用一个蓝图（装配全在表里）；`ActorTag` 留空也行，只有要手摆进关卡时才填 |
| `DT_TowerBaseStats` | 三行，每行 `ActorTag` = `TD.Tower.Mage.Single` / `.Splash` / `.Slow`：`BaseAttackDamage` / `BaseAttackRange` / `BaseAttackInterval` / `BaseGold` —— 缺行就是属性全 0（会打橙色 `[GAS] … 属性行找不到`） |
| `DT_EnemyBaseStats` | 一行起：`ActorTag` = `TD.Enemy.Minion`（C++ 敌人类的默认身份 tag；12.13 的快速 / 飞行敌人用 BP 子类改 `CharacterTag` 成 `TD.Enemy.Fast` / `.Flying`，各配一行） |
| `DT_HeroBaseStats` | 每行 `ActorTag` = 对应英雄的 `CharacterTag`（`Sd.Character.*`）；主项目的英雄 BP 本来就填了这个 tag，照抄进表即可 |
| `DT_AbilityDefs` | 三行：`AbilityClass`（`GA_Shoot_Single` / `_Splash` / `_Slow`）+ `AbilityTag` + `TriggerEventTag` + `CooldownTags` / `CooldownTime` / `CostValue`；**触发事件以这张表为唯一真源**，漏填这个能力就不会被事件唤醒 |

**行名对齐（一次性）**：三张属性表登记时 `KeyProperty="ActorTag"`（`Config/DefaultGame.ini` 里塔 / 敌人两条已改），
所以编辑器里跑一次「行名整理」工具就能把行名刷成 tag 名（`TD.Tower.Mage.Single` …），之后 `FindRow` 是 O(1)。
不刷也能跑（`FBaseStats` 是扫 `ActorTag` 列找行），只是慢一点。

**`FBaseStats::ActorClass` 已删（12.12 定）**：行键只剩身份 tag 一个 —— 原来「tag 优先、按类兜底」会让
「BP 子类改名 / 新建子类」必须回去改表，而且三座塔共用一个类时按类匹配会命中同一行。
代价只有一个：**宿主没设 tag 就查不到行**（属性全 0），所以 `InitializeBaseAttributes` 找不到行时打橙色告警
`[GAS] … 的属性行找不到（身份 tag「…」），属性全 0`。



