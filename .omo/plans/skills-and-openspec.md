# 璁″垝涓€锛歋kills 瀹¤琛ュ厖 + OpenSpec 瀹夎鍚敤

## TL;DR

> **蹇€熸憳瑕?*锛氬 23 涓凡鏈?Skill 鍋氬畬鏁村璁″苟琛ュ厖鍐呭锛?6 涓?STUB + 7 涓?PARTIAL 鈫?鍏ㄩ儴杈惧埌鍙敤鏍囧噯锛夛紝瀹夎 OpenSpec 骞跺惎鐢?SDD 宸ヤ綔娴侊紝瑙ｅ喅 PowerShell 鎵ц绛栫暐闃诲闂銆?>
> **浜や粯鐗?*锛?> - 23 涓?Skill 鍏ㄩ儴鍏峰瀹屾暣 SKILL.md锛圥urpose + When to Use + Inputs + Outputs + Steps锛?> - 鏂板缂哄け鐨?7 涓牳蹇?Skill锛坧lanning銆乧oding銆乿alidation銆乸r銆乥ranch-lifecycle銆乷wner-gate銆乤udit锛?> - OpenSpec 鍏ㄥ眬瀹夎 + 椤圭洰鍒濆鍖?> - `.agents/` 涓?OpenSpec 鐩綍鐨勫吋瀹归厤缃?>
> **棰勮宸ヤ綔閲?*锛歁edium
> **骞惰鎵ц**锛歒ES 鈥?2 涓?Wave
> **鍏抽敭璺緞**锛氫慨澶?PS 鎵ц绛栫暐 鈫?瀹夎 OpenSpec 鈫?init 鈫?Skills 鎵归噺琛ュ厖

---

## Context

### 闇€姹傛潵婧?鐢ㄦ埛瑕佹眰锛?1. 瑙勫垝椤圭洰鐨?Skills锛岀Н绱垚 AI Agent 鏍稿績璧勪骇
2. 瀹夎 OpenSpec 骞跺惎鐢?SSD锛圫pec-Driven Development锛?
### 褰撳墠鐘舵€?
**Skills 瀹¤缁撴灉**锛?026-05-28锛夛細

| 璇勭骇 | 鏁伴噺 | Skill 鍒楄〃 |
|------|------|-----------|
| COMPLETE锛?/5 绔犺妭锛?| **0** | 锛堟棤锛?|
| PARTIAL锛?-4 绔犺妭锛?| **7** | branch-cleanup, context-pruning, docs-migration, issue-triage, local-validation, pr-review, ui-ux-pro-max |
| STUB锛?-2 绔犺妭锛?| **16** | ci-workflow-review, code-review, debug-radar, docs-whisperer, git-commit, issue-gardener, issue-splitter, pr-narrator, qt-cmake-qml-debug, release-executor, repo-cartographer, retrospective-bot, screen-recording, screenshot-capture, security-buddy, spec-aligner |

鍏抽敭鍙戠幇锛?- **0 涓?Skill 鏈?Outputs 绔犺妭** 鈥?鍏ㄩ儴缂哄け鍏抽敭鐨勫彲楠岃瘉杈撳嚭瀹氫箟
- 鍏ㄩ儴 23 涓?Skill 浠呭惈 SKILL.md 鍗曚釜鏂囦欢锛屾棤杈呭姪妯℃澘/绀轰緥/鑴氭湰
- `docs/05-ai-project-os/README.md` 瑕佹眰 9 涓牳蹇?AI Skill锛圥roject Context / Issue Intake / Planning / Coding / Validation / PR / Branch Lifecycle / Owner Gate / Audit锛夛紝鍏朵腑 **7 涓湪 `.agents/skills/` 涓病鏈夊搴斿疄鐜?*

**OpenSpec 鐜**锛?- Node.js v24.14.0 鉁咃紙婊¤冻 鈮?0.19.0 瑕佹眰锛?- PowerShell 鎵ц绛栫暐 **Restricted** 鉂?鈥?闃绘 npm/npx 杩愯
- 椤圭洰鏃?openspec/ 鐩綍鎴栭厤缃?- 椤圭洰宸叉湁 `.opencode/` 鐩綍锛堟湁 opencode.json锛? `.agents/` 瑙勮寖鐩綍
- OpenSpec 榛樿涓?`.opencode/commands/` 鍜?`.opencode/skills/` 鐢熸垚閰嶇疆锛岄渶娉ㄦ剰涓?`.agents/` 鐨勫吋瀹?
---

## Work Objectives

### 鏍稿績鐩爣
1. 灏?23 涓?Skill 浠庡綋鍓嶇殑瀛樻牴/閮ㄥ垎鐘舵€佹彁鍗囧埌瀹屾暣鍙敤鐘舵€?2. 琛ラ綈 AI Project OS 瑙勮寖瑕佹眰鐨勪絾缂哄け鐨勬牳蹇?Skill
3. 瀹夎 OpenSpec 骞跺湪椤圭洰涓惎鐢?SDD 宸ヤ綔娴?
### 鍏蜂綋浜や粯鐗?- [x] 23 涓?SKILL.md 鍏ㄩ儴琛ュ厖瀹屾暣锛圥urpose + When to Use + Inputs + Outputs + Steps锛?- [x] 鏂板 7 涓牳蹇?Skill锛歱lanning, coding, validation, pr, branch-lifecycle, owner-gate, audit
- [x] OpenSpec 鍏ㄥ眬瀹夎 + 椤圭洰鍒濆鍖?- [x] `.agents/` 涓?OpenSpec 鐢熸垚鐩綍鐨勫吋瀹归厤缃?- [x] PowerShell 鎵ц绛栫暐淇锛堝閫夋嫨姝ゆ硶锛?
### Must Have
- 姣忎釜 Skill 蹇呴』鏈夊彲楠岃瘉鐨?QA 鍦烘櫙锛圤utputs 绔犺妭 + 璇佹嵁璺緞锛?- OpenSpec 瀹夎鍚庤兘杩愯 `openspec --version` 鍜?`openspec list`
- Skills 蹇呴』淇濈暀鍦?`.agents/skills/` 浣滀负鍞竴瑙勮寖婧?- 鏂板 Skill 蹇呴』閫氳繃 Owner Gate 瀹℃壒

### Must NOT Have
- 涓嶅垹闄ゅ凡鏈夌殑 `.agents/skills/` 缁撴瀯鍘昏繋鍚?OpenSpec
- 涓嶅湪鏈鍒掍腑鎵ц瀹為檯鐨?SDD 瑙勮寖缂栧啓锛堜粎瀹夎鍚敤妗嗘灦锛?- 涓嶅皢 OpenSpec 鐢熸垚閰嶇疆浣滀负 `.agents/` 鐨勮鐩栨簮
- 涓嶆敼鍙橀」鐩凡鏈夌殑 AGENTS.md 鍏ュ彛瑙勮寖

---

## Verification Strategy

### 娴嬭瘯鍐崇瓥
- **鑷姩鍖栨祴璇?*锛氭棤锛堣繖鏄不鐞?閰嶇疆宸ヤ綔锛?- **Agent-Executed QA**锛氭瘡涓?Task 蹇呴』鍖呭惈鍙繍琛岀殑楠岃瘉鍦烘櫙

### QA 绛栫暐
- **CLI 楠岃瘉**锛歚openspec --version`銆乣openspec list`銆乣openspec validate`
- **鏂囦欢楠岃瘉**锛氭鏌?openspec/ 鐩綍缁撴瀯鏄惁姝ｇ‘鐢熸垚
- **鍐呭楠岃瘉**锛氶€愭枃浠舵鏌?SKILL.md 鏄惁鍖呭惈瀹屾暣 5 绔犺妭
- **闆嗘垚楠岃瘉**锛氭鏌?OpenSpec 鐢熸垚鐨勫懡浠ゆ槸鍚︿笌 `.agents/` 鍏煎

---

## Execution Strategy

```
Wave 1 (骞惰 鈥?鐜淇 + OpenSpec 瀹夎 + Skill 妗嗘灦瀹氫箟):
鈹溾攢鈹€ 1. PowerShell 鎵ц绛栫暐淇 [quick]
鈹溾攢鈹€ 2. OpenSpec 鍏ㄥ眬瀹夎 [quick]
鈹溾攢鈹€ 3. OpenSpec 椤圭洰鍒濆鍖?[quick]
鈹溾攢鈹€ 4. OpenSpec 閰嶇疆涓?.agents/ 鍏煎閫傞厤 [unspecified-high]
鈹溾攢鈹€ 5. Skill 璐ㄩ噺鏍囧噯瀹氫箟 + 妯℃澘 [writing]

Wave 2 (骞惰 鈥?Skills 鎵归噺琛ュ厖锛屾寜缁勫苟琛?:
鈹溾攢鈹€ 6. 16 涓?STUB Skill 琛ュ厖锛堟壒娆?A锛? 涓級 [writing]
鈹溾攢鈹€ 7. 16 涓?STUB Skill 琛ュ厖锛堟壒娆?B锛? 涓級 [writing]
鈹溾攢鈹€ 8. 7 涓?PARTIAL Skill 澧炲己 [writing]
鈹溾攢鈹€ 9. 鏂板 7 涓己澶辨牳蹇?Skill [writing]
鈹溾攢鈹€ 10. Skills 绱㈠紩 + 瀹屾暣鎬т笌闆嗘垚楠岃瘉 [unspecified-high]

Wave FINAL:
鈹溾攢鈹€ F1. 璁″垝鍚堣瀹¤ (oracle)
鈹溾攢鈹€ F2. 璐ㄩ噺瀹℃煡 (unspecified-high)
鈹溾攢鈹€ F3. QA 鎵ц (unspecified-high)
鈹斺攢鈹€ F4. 鑼冨洿蹇犺瘹搴︽鏌?(deep)

鍏抽敭璺緞锛? 鈫?2 鈫?3 鈫?4 鈫?5 鈫?6-9 鈫?10 鈫?F1-F4
骞惰鍔犻€燂細~60% 蹇簬椤哄簭鎵ц
鏈€澶у苟鍙戯細Wave 1: 5, Wave 2: 4
```

---

## TODOs

- [x] 1. **淇 PowerShell 鎵ц绛栫暐**

  **What to do**锛?  - 褰撳墠 PS 鎵ц绛栫暐涓?`Restricted`锛岄樆姝?npm/npx 杩愯鑴氭湰
  - 鏂规 A锛堟帹鑽愶級锛氱敤 cmd.exe 鏇夸唬 PowerShell 杩愯 npm 鍛戒护锛坄cmd /c npm install -g @fission-ai/openspec@latest`锛?  - 鏂规 B锛氫互绠＄悊鍛樿韩浠借繍琛?`Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser`
  - 楠岃瘉 npm 鍙甯歌繍琛岋細`cmd /c npm --version`

  **Must NOT do**锛?  - 涓嶄慨鏀圭郴缁熺骇鎵ц绛栫暐锛坄-Scope LocalMachine`锛?  - 涓嶇粫杩囧畨鍏ㄦ満鍒讹紙涓嶈缃?Unrestricted锛?
  **Recommended Agent Profile**锛?  - **Category**: `quick`
    - 鍘熷洜锛氬崟涓€鐜閰嶇疆浠诲姟锛屾搷浣滄爣鍑嗗寲
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1锛堜笌 Task 2 骞惰锛?  - **Blocks**: Task 2
  - **Blocked By**: None

  **Acceptance Criteria**锛?  - [x] `cmd /c npm --version` 杈撳嚭姝ｅ父鐗堟湰鍙?
  **QA Scenarios**锛?  ```
  Scenario: npm 姝ｅ父鍙墽琛?    Tool: Bash锛坈md /c锛?    Preconditions: 鏃?    Steps:
      1. 鎵ц cmd /c npm --version
    Expected Result: 杈撳嚭 npm 鐗堟湰鍙凤紙濡?10.x.x锛?    Evidence: .omo/evidence/task-1-npm-version.txt
  ```

  **Commit**: YES锛堜笌 Task 2 鍚堝苟锛?  - Message: `chore(env): fix npm execution policy for OpenSpec install`
  - Files: 鏃狅紙鐜淇锛屼笉娑夊強椤圭洰鏂囦欢锛?
  **楠岃瘉缁撴灉**锛歯pm v11.9.0 閫氳繃 cmd.exe 姝ｅ父杩愯 鉁?
- [x] 2. **鍏ㄥ眬瀹夎 OpenSpec CLI**

  **What to do**锛?  - 杩愯 `cmd /c npm install -g @fission-ai/openspec@latest`
  - 楠岃瘉瀹夎锛歚cmd /c openspec --version`
  - 纭鐗堟湰鍙?鈮?0.15.0

  **Must NOT do**锛?  - 涓嶅畨瑁呭埌椤圭洰灞€閮ㄤ緷璧栵紙`--save-dev`锛?  - 涓嶄慨鏀归」鐩殑 package.json

  **Recommended Agent Profile**锛?  - **Category**: `quick`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: NO锛堜緷璧?Task 1锛?  - **Parallel Group**: Wave 1 椤哄簭
  - **Blocks**: Task 3
  - **Blocked By**: Task 1

  **Acceptance Criteria**锛?  - [x] `cmd /c openspec --version` 杈撳嚭璇箟鐗堟湰鍙?
  **QA Scenarios**锛?  ```
  Scenario: OpenSpec CLI 鍙墽琛?    Tool: Bash锛坈md /c锛?    Preconditions: Task 1 瀹屾垚
    Steps:
      1. cmd /c openspec --version
    Expected Result: 杈撳嚭濡?v0.15.0 鏍煎紡鐨勭増鏈彿
    Evidence: .omo/evidence/task-2-openspec-version.txt
  ```

  **Commit**: YES锛堜笌 Task 1 鍚堝苟锛?
- [x] 3. **OpenSpec 椤圭洰鍒濆鍖?*

  **What to do**锛?  - 鍦ㄩ」鐩牴鐩綍杩愯 `cmd /c openspec init`
  - 纭鐢熸垚鐩綍缁撴瀯锛?    ```
    openspec/
    鈹溾攢鈹€ specs/
    鈹溾攢鈹€ changes/
    鈹斺攢鈹€ config.yaml
    ```
  - 妫€鏌?`openspec/config.yaml` 鍐呭鏄惁姝ｇ‘
  - 杩愯 `cmd /c openspec list` 纭鏃犲紓甯?
  **Must NOT do**锛?  - 涓嶈鐩栨垨鍒犻櫎 `docs/05-ai-project-os/` 宸叉湁瑙勮寖
  - 涓嶅垹闄?`.agents/` 鐩綍

  **Recommended Agent Profile**锛?  - **Category**: `quick`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: NO
  - **Blocks**: Task 4
  - **Blocked By**: Task 2

  **Acceptance Criteria**锛?  - [x] `openspec/` 鐩綍瀛樺湪涓斿寘鍚?specs/銆乧hanges/銆乧onfig.yaml
  - [x] `openspec list` 鍛戒护鎵ц鎴愬姛
  - [x] `openspec validate` 閫氳繃

  **QA Scenarios**锛?  ```
  Scenario: OpenSpec 椤圭洰鍒濆鍖栨甯?    Tool: Bash
    Preconditions: OpenSpec 宸插叏灞€瀹夎
    Steps:
      1. openspec list
    Expected Result: 鏃犻敊璇緭鍑猴紝鍒楀嚭褰撳墠 changes锛堝垵濮嬩负绌猴級
    Evidence: .omo/evidence/task-3-openspec-list.txt
  ```

  **Commit**: YES
  - Message: `chore(openspec): initialize OpenSpec SDD framework`
  - Files: `openspec/` 鐩綍鍏ㄩ儴

- [x] 4. **OpenSpec 閰嶇疆閫傞厤锛堜笌 `.agents/` 鍏煎锛?*

  **What to do**锛?  - 杩愯 `cmd /c openspec update` 璁?OpenSpec 鐢熸垚 AI 宸ュ叿閰嶇疆
  - 妫€鏌?OpenSpec 鏄惁鍦?`.opencode/commands/` 鍜?`.opencode/skills/` 涓敓鎴愪簡鍐呭
  - 濡傛灉 OpenSpec 鐢熸垚鐨?commands/skills 涓?`.agents/` 鍐茬獊锛屽垱寤洪€傞厤灞傦細
    - `.opencode/commands/` 鈫?淇濈暀涓?OpenSpec 鐢熸垚鐨勫吋瀹瑰眰
    - `.agents/skills/` 鈫?淇濇寔涓哄敮涓€瑙勮寖婧愶紝涓嶅仛瑕嗙洊
    - 鍦?`openspec/config.yaml` 涓缃笉瑕嗙洊 `.agents/` 鐨勯€夐」锛堝鏈夛級
  - 鍐欏叆鏂囨。璇存槑涓や釜鐩綍鐨勫叧绯?
  **Must NOT do**锛?  - 涓嶅垹闄?`.agents/` 鍐呭
  - 涓嶅皢 OpenSpec 鐢熸垚鐗╂爣璁颁负瑙勮寖婧?
  **Recommended Agent Profile**锛?  - **Category**: `unspecified-high`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: NO锛堜緷璧?Task 3锛?  - **Blocks**: Task 5
  - **Blocked By**: Task 3

  **References**锛?  - `.agents/README.md` 鈥?瑙勮寖婧愬畾涔?  - `.opencode/opencode.json` 鈥?褰撳墠宸ュ叿閰嶇疆
  - `openspec/config.yaml` 鈥?OpenSpec 閰嶇疆

  **Acceptance Criteria**锛?  - [x] OpenSpec 鍛戒护鍙湪 `.opencode/` 涓纭敓鎴愪笖涓嶇牬鍧忕幇鏈夐厤缃?  - [x] `.agents/skills/` 鍐呭鏈彈褰卞搷
  - [x] 鍏煎绛栫暐宸插啓鍏ユ枃妗?
  **QA Scenarios**锛?  ```
  Scenario: OpenSpec 涓?.agents/ 鍏煎
    Tool: Bash
    Preconditions: Task 3 瀹屾垚
    Steps:
      1. 妫€鏌?.agents/skills/ 鍒楄〃鏄惁瀹屾暣鏃犲彉鍖?      2. 妫€鏌?OpenSpec 鐢熸垚鐨?.opencode/commands/ 鍐呭
    Expected Result: .agents/skills/ 23 涓洰褰曞叏閮ㄥ瓨鍦紱OpenSpec 鍛戒护鍦?.opencode/ 涓?    Evidence: .omo/evidence/task-4-compatibility-check.txt
  ```

  **Commit**: YES锛堜笌 Task 3 鍚堝苟锛?
- [x] 5. **瀹氫箟 Skill 璐ㄩ噺鏍囧噯 + 鍒涘缓妯℃澘**

  **What to do**锛?  - 瀹氫箟 Skill 鐨勫畬鏁寸粨鏋勬ā鏉匡細
    ```markdown
    ---
    name: <skill-name>
    description: <one-line>
    ---
    
    ## Purpose
    [涓轰粈涔堣鐢╙
    
    ## When to use
    [浠€涔堟儏鍐典笅搴旇鍔犺浇姝?Skill]
    
    ## Inputs
    [闇€瑕佺殑杈撳叆鍙傛暟/涓婁笅鏂嘳
    
    ## Outputs
    [鎵ц鍚庣殑浜у嚭鐗?+ 璇佹嵁璺緞]
    
    ## Steps
    [璇︾粏姝ラ]
    ```
  - 瀹氫箟 Skill 璐ㄩ噺闂ㄧ锛?    - 蹇呴』鏈?Purpose 鍜?When to use
    - 蹇呴』鏈?Inputs 鍜?Outputs
    - 蹇呴』鏈?Steps锛堚墺3 姝ワ級
    - 蹇呴』鏈?QA 鍦烘櫙锛堚墺1 涓級
    - 鏂囦欢澶у皬 鈮?1KB锛堟帓闄ゅ瓨鏍癸級
  - 灏嗘ā鏉垮啓鍏?`.agents/skills/TEMPLATE.md`
  - 鏇存柊 `.agents/README.md` 寮曠敤妯℃澘

  **Must NOT do**锛?  - 涓嶅湪姝や换鍔′腑淇敼宸叉湁 Skill锛堝悗缁换鍔″鐞嗭級

  **Recommended Agent Profile**锛?  - **Category**: `writing`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1锛堜笌 Task 1-4 骞惰锛?  - **Blocks**: Tasks 6-9
  - **Blocked By**: None

  **References**锛?  - `docs/05-ai-project-os/README.md` 鈥?AI Project OS 涓畾涔夌殑 9 涓牳蹇?Skill 瑕佹眰
  - `.agents/skills/branch-cleanup/SKILL.md` 鈥?鍙傝€冨凡鏈夌殑 PARTIAL Skill 缁撴瀯

  **Acceptance Criteria**锛?  - [x] `.agents/skills/TEMPLATE.md` 瀛樺湪涓斿寘鍚畬鏁?5 绔犺妭
  - [x] 璐ㄩ噺闂ㄧ瀹氫箟鍐欏叆妯℃澘鎴栫嫭绔嬫枃妗?
  **QA Scenarios**锛?  ```
  Scenario: 妯℃澘缁撴瀯瀹屾暣
    Tool: Bash
    Preconditions: 鏃?    Steps:
      1. 妫€鏌?TEMPLATE.md 鏄惁鍖呭惈 Purpose/When to use/Inputs/Outputs/Steps
    Expected Result: 5 涓珷鑺傚叏閮ㄥ瓨鍦?    Evidence: .omo/evidence/task-5-template-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): add skill quality standard and template`
  - Files: `.agents/skills/TEMPLATE.md`, `.agents/README.md`

- [x] 6. **琛ュ厖 16 涓?STUB Skill锛堟壒娆?A锛? 涓級**

  **What to do**锛?  - 鍩轰簬 TEMPLATE.md锛圱ask 5 浜у嚭锛夛紝涓轰互涓?8 涓?STUB Skill 琛ュ厖瀹屾暣 SKILL.md锛?    - `ci-workflow-review`锛欳I workflow 瀹℃煡姝ラ銆丟itHub Actions 妫€鏌ラ」
    - `code-review`锛氫唬鐮佸鏌ユ祦绋嬨€佹鏌ユ竻鍗曘€佸父瑙侀棶棰?    - `debug-radar`锛氶棶棰樺畾浣嶆柟娉曡銆佹棩蹇楀垎鏋愭楠?    - `docs-whisperer`锛氭枃妗ｅ鏍搞€佷竴鑷存€ф鏌ユ楠?    - `git-commit`锛氭彁浜よ鑼冦€乧ommit message 鏍煎紡銆侀鎻愪氦妫€鏌?    - `issue-gardener`锛欼ssue 缁存姢銆佹爣绛剧鐞嗐€佺姸鎬佽窡韪?    - `issue-splitter`锛欼ssue 鎷嗗垎鍘熷垯銆佺矑搴︽爣鍑?    - `pr-narrator`锛歅R 鎻忚堪鐢熸垚銆佸彉鏇存憳瑕?  - 姣忎釜 SKILL.md 蹇呴』鍖呭惈瀹屾暣鐨?5 绔犺妭 + 鑷冲皯 1 涓?QA 鍦烘櫙绀轰緥

  **Must NOT do**锛?  - 涓嶆敼鍙?Skill 鍚嶇О鎴栫洰褰曠粨鏋?  - 涓嶅垹闄ゅ凡鏈夊唴瀹癸紙濡?Description锛?
  **Recommended Agent Profile**锛?  - **Category**: `writing`
  - **Skills**: 鏃犵壒娈婇渶姹?  - **Reason**: 8 涓?Skill 鍐呭鐙珛锛屽彲鍦ㄤ竴涓换鍔′腑鎵归噺澶勭悊

  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2锛堜笌 Tasks 7銆?銆? 骞惰锛?  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**锛?  - `.agents/skills/TEMPLATE.md` 鈥?Skill 璐ㄩ噺鏍囧噯
  - `docs/05-ai-project-os/README.md` 鈥?AI Project OS 涓殑 Skill 瀹氫箟鍙傝€?  - 椤圭洰鐜版湁鏂囨。鍜岃鍒欎腑鐩稿叧鎻忚堪

  **Acceptance Criteria**锛?  - [x] 8 涓?SKILL.md 鍏ㄩ儴鍖呭惈 Purpose銆乄hen銆両nputs銆丱utputs銆丼teps
  - [x] 姣忎釜鏂囦欢澶у皬 鈮?1KB
  - [x] 姣忎釜鍖呭惈鑷冲皯 1 涓?QA 鍦烘櫙

  **QA Scenarios**锛?  ```
  Scenario: 8 涓?STUB Skill 瀹屾暣鎬ф鏌?    Tool: Bash
    Preconditions: 鏃?    Steps:
      1. 瀵规瘡涓?SKILL.md 妫€鏌ユ槸鍚﹀寘鍚?5 涓珷鑺傛爣璁?    Expected Result: 8 涓枃浠跺叏閮ㄩ€氳繃 5 绔犺妭妫€鏌?    Evidence: .omo/evidence/task-6-stub-batch-a-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): complete 8 STUB skills batch A`
  - Files: 8 涓?SKILL.md 鏂囦欢

- [x] 7. **琛ュ厖 16 涓?STUB Skill锛堟壒娆?B锛? 涓級**

  **What to do**锛?  - 涓轰互涓?8 涓?STUB Skill 琛ュ厖瀹屾暣 SKILL.md锛?    - `qt-cmake-qml-debug`锛歈t 椤圭洰鏋勫缓銆丵ML 璋冭瘯銆丆Make 閰嶇疆姝ラ
    - `release-executor`锛氬彂甯冩祦绋嬨€佺増鏈彿鏇存柊銆佹墦鍖呮楠?    - `repo-cartographer`锛氫唬鐮佸簱缁撴瀯鍒嗘瀽銆佹ā鍧楁槧灏勬楠?    - `retrospective-bot`锛氬洖椤句細璁€佹敼杩涢」璺熻釜姝ラ
    - `screen-recording`锛氬綍灞忔搷浣溿€丗Fmpeg 鍙傛暟銆佽瘉鎹噰闆嗘楠?    - `screenshot-capture`锛氭埅鍥炬搷浣溿€丳laywright 鎴浘銆佸姣旀楠?    - `security-buddy`锛氬畨鍏ㄥ鏌ユ楠ゃ€丱WASP 妫€鏌ラ」銆佸瘑閽ユ壂鎻?    - `spec-aligner`锛氳鑼冨榻愩€佷竴鑷存€ф鏌ユ楠?  - 涓?Task 6 鐩稿悓鐨勮川閲忔爣鍑?
  **Must NOT do**锛?  - 涓嶄笌鍏朵粬 Skill 鍐呭閲嶅彔锛堥伩鍏嶉噸澶嶇淮鎶わ級

  **Recommended Agent Profile**锛?  - **Category**: `writing`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2锛堜笌 Tasks 6銆?銆? 骞惰锛?  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **Acceptance Criteria**锛?  - 鍚?Task 6

  **QA Scenarios**锛?  - 鍚?Task 6锛堣鐩?8 涓枃浠讹級

  **Commit**: YES
  - Message: `feat(skills): complete 8 STUB skills batch B`

- [x] 8. **澧炲己 7 涓?PARTIAL Skill**

  **What to do**锛?  - 涓轰互涓?7 涓?PARTIAL Skill 琛ュ厖缂哄け绔犺妭锛堥噸鐐规槸 Outputs 鍜?Steps锛夛細
    - `branch-cleanup`锛氳ˉ鍏?Outputs锛堝凡娓呯悊鐨勫垎鏀垪琛級鍜?Steps 缁嗗寲
    - `context-pruning`锛氳ˉ鍏?Outputs锛堝帇缂╁悗鐨勬憳瑕佸唴瀹圭ず渚嬶級鍜?Steps 缁嗗寲
    - `docs-migration`锛氳ˉ鍏?Outputs锛堣縼绉诲悗鐨勬枃浠舵槧灏勶級鍜?Steps 缁嗗寲
    - `issue-triage`锛氳ˉ鍏?Outputs锛堝垎绫荤粨鏋溿€佹爣绛惧缓璁級鍜?Steps 缁嗗寲
    - `local-validation`锛氳ˉ鍏?Outputs锛堥獙璇佹姤鍛婃牸寮忋€佽瘉鎹矾寰勶級
    - `pr-review`锛氳ˉ鍏?Outputs锛堝鏌ユ姤鍛婃ā鏉裤€乂erdict 杈撳嚭鏍煎紡锛?    - `ui-ux-pro-max`锛氳ˉ鍏?Outputs锛堣璁′骇鍑虹墿鍒楄〃锛夊拰 Steps 缁嗗寲
  - 纭繚姣忎釜鏂囦欢 鈮?2KB锛圥ARTIAL 搴旀湁鏇村瀹炶川鎬у唴瀹癸級

  **Must NOT do**锛?  - 涓嶉噸鍐欏凡鏈夊唴瀹癸紝鍙閲忚ˉ鍏?
  **Recommended Agent Profile**锛?  - **Category**: `writing`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**锛?  - 鍚勪釜 Skill 鐜版湁鐨?SKILL.md 鈥?淇濈暀宸叉湁鍐呭
  - `.agents/skills/TEMPLATE.md` 鈥?Outputs 鍜?Steps 鐨勬牸寮忚鑼?
  **Acceptance Criteria**锛?  - [x] 7 涓枃浠跺叏閮ㄥ寘鍚畬鏁?5 绔犺妭
  - [x] 姣忎釜鏂囦欢 鈮?2KB

  **QA Scenarios**锛?  ```
  Scenario: PARTIAL Skill 澧炲己妫€鏌?    Tool: Bash
    Preconditions: 鏃?    Steps:
      1. 瀵规瘡涓?SKILL.md 妫€鏌ユ枃浠跺ぇ灏忓拰绔犺妭瀹屾暣鎬?    Expected Result: 7 涓枃浠跺叏閮?鈮?2KB 涓斿寘鍚?5 绔犺妭
    Evidence: .omo/evidence/task-8-partial-enhanced-check.txt
  ```

  **Commit**: YES锛堜笌 Task 6 鍚堝苟锛?  - Message: `feat(skills): enhance 7 PARTIAL skills with Outputs and Steps`

- [x] 9. **鏂板 7 涓己澶辩殑鏍稿績 Skill**

  **What to do**锛?  - 渚濇嵁 `docs/05-ai-project-os/README.md` 搂4 瀹氫箟鐨?9 涓牳蹇?AI Skill锛屽綋鍓嶇己灏戜互涓?7 涓細
    1. `planning`锛氭墽琛岃鍒掔敓鎴愩€乻cope 瀹氫箟銆侀闄╁垽鏂?    2. `coding`锛氫唬鐮佷慨鏀硅鑼冦€佷竴鑷存€ц姹傘€丵t/QML/C++ 涓撻」
    3. `validation`锛氭湰鍦伴獙璇佹祦绋嬨€佹瀯寤?娴嬭瘯/smoke 鎵ц
    4. `pr`锛歅R 鍒涘缓娴佺▼銆佸叧鑱?Issue銆佸彉鏇磋寖鍥存弿杩?    5. `branch-lifecycle`锛氬垎鏀敓鍛藉懆鏈熺鐞嗐€佸悎骞跺悗娓呯悊
    6. `owner-gate`锛歄wner Gate 瑙﹀彂鏉′欢銆佸鎵规祦绋?    7. `audit`锛氬璁″洖鍐欍€佹墽琛岀粨鏋滄牸寮忓寲銆丟itHub 鍥炲啓
  - 鍦?`.agents/skills/` 涓嬪垱寤哄搴旂洰褰曞拰 SKILL.md
  - 姣忎釜蹇呴』婊¤冻 Task 5 瀹氫箟鐨勮川閲忔爣鍑?
  **Must NOT do**锛?  - 涓嶄笌宸叉湁 Skill 鑱岃矗閲嶅彔锛堝 branch-cleanup 涓?branch-lifecycle 鐨勮竟鐣岋級
  - 涓嶆浛浠?AGENTS.md 涓殑瑙勫垯瀹氫箟锛圫kill 鏄搷浣滄寚鍗楋紝闈炶鍒欐簮锛?
  **Recommended Agent Profile**锛?  - **Category**: `writing`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 10
  - **Blocked By**: Task 5

  **References**锛?  - `docs/05-ai-project-os/README.md` 搂4 鈥?9 涓牳蹇?Skill 瀹氫箟
  - `AGENTS.md` 鈥?鐜版湁瑙勫垯瀹氫箟锛圫kill 涓嶉噸澶嶈鍒欙紝鍙彁渚涙搷浣滄楠わ級
  - `.agents/rules/` 鈥?鍚勯鍩熻缁嗚鍒?
  **Acceptance Criteria**锛?  - [x] 7 涓柊鐩綍鍜?SKILL.md 鍏ㄩ儴鍒涘缓
  - [x] 姣忎釜 鈮?1KB 涓斿寘鍚畬鏁?5 绔犺妭
  - [x] 鑱岃矗涓嶄笌宸叉湁 Skill 閲嶅彔

  **QA Scenarios**锛?  ```
  Scenario: 鏂板 Skill 妫€鏌?    Tool: Bash
    Preconditions: 鏃?    Steps:
      1. 妫€鏌?7 涓洰褰曟槸鍚﹀瓨鍦ㄤ簬 .agents/skills/
      2. 瀵规瘡涓?SKILL.md 妫€鏌ョ珷鑺傚畬鏁存€?      3. 瀵规瘮宸叉湁 Skill 妫€鏌ヨ亴璐ｉ噸鍙?    Expected Result: 7 涓柊 Skill 鍒涘缓鎴愬姛锛屾棤鑱岃矗閲嶅彔
    Evidence: .omo/evidence/task-9-new-skills-check.txt
  ```

  **Commit**: YES
  - Message: `feat(skills): add 7 missing core skills per AI Project OS`
  - Files: 7 涓柊鐩綍鍜?SKILL.md

- [x] 10. **Skills 绱㈠紩鏇存柊 + 瀹屾暣鎬ч獙璇?*

  **What to do**锛?  - 鏇存柊 `.agents/README.md` 涓殑 Skills 鐩綍绱㈠紩锛堝綋鍓?23 鈫?30 涓級
  - 杩愯瀹屾暣鎬ч獙璇佽剼鏈紙鎴栨墜鍔ㄦ鏌ワ級锛?    - 鎵€鏈?30 涓?SKILL.md 蹇呴』鍖呭惈 5 绔犺妭
    - 鎵€鏈夋枃浠?鈮?1KB锛堟柊澧炵殑 7 涓?鈮?1KB锛屽寮虹殑 7 涓?鈮?2KB锛?    - Outputs 绔犺妭蹇呴』瀛樺湪锛堜箣鍓?0 涓?Skill 鏈?Outputs锛?  - 瀵规湭鑳借揪鏍囩殑 Skill 鍒涘缓琛ヤ竵 Issue 鎴栨爣璁?TODO

  **Must NOT do**锛?  - 涓嶅湪姝や换鍔′腑淇敼鍐呭锛堝彧楠岃瘉鍜岀储寮曪級

  **Recommended Agent Profile**锛?  - **Category**: `unspecified-high`
  - **Skills**: 鏃犵壒娈婇渶姹?
  **Parallelization**锛?  - **Can Run In Parallel**: NO
  - **Blocks**: F1-F4
  - **Blocked By**: Tasks 6, 7, 8, 9

  **Acceptance Criteria**锛?  - [x] `.agents/README.md` 绱㈠紩鍖呭惈鍏ㄩ儴 30 涓?Skill
  - [x] 100% 鐨?SKILL.md 鍖呭惈 5 涓珷鑺?  - [x] 100% 鐨?SKILL.md 鏂囦欢 鈮?1KB
  - [x] 100% 鐨?SKILL.md 鍖呭惈 Outputs 绔犺妭

  **QA Scenarios**锛?  ```
  Scenario: Skills 瀹屾暣鎬ч獙璇?    Tool: Bash
    Preconditions: Tasks 5-9 瀹屾垚
    Steps:
      1. 閬嶅巻 .agents/skills/*/SKILL.md
      2. 瀵规瘡涓枃浠舵鏌ワ細鏂囦欢澶у皬銆佺珷鑺傛爣璁?    Expected Result: 鎵€鏈?30 涓€氳繃妫€鏌?    Evidence: .omo/evidence/task-10-skills-full-audit.txt
  
  Scenario: OpenSpec 闆嗘垚妫€鏌?    Tool: Bash
    Preconditions: Tasks 1-4 瀹屾垚
    Steps:
      1. openspec list
      2. openspec validate
    Expected Result: 鍛戒护姝ｅ父鎵ц
    Evidence: .omo/evidence/task-10-openspec-check.txt
  ```

  **Commit**: YES
  - Message: `chore(skills): update index and verify all 30 skills`
  - Files: `.agents/README.md`

---

## Final Verification Wave

- [x] F1. **璁″垝鍚堣瀹¤** 鈥?`oracle`
  閫愭潯鏍稿璁″垝涓殑 Must Have / Must NOT Have銆傛鏌ワ細OpenSpec 鏄惁宸插畨瑁咃紙`openspec --version`锛夛紝鎵€鏈?30 涓?SKILL.md 鏄惁瀹屾暣锛宍.agents/` 鏄惁鏈瑕嗙洊銆?  杈撳嚭锛歚Must Have [N/N] | Must NOT Have [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **璐ㄩ噺瀹℃煡** 鈥?`unspecified-high`
  鎶芥煡 10 涓?SKILL.md锛堥殢鏈洪€夋嫨锛夛紝閫愭潯楠岃瘉 Steps 鐨勫彲鎿嶄綔鎬с€両nputs 鐨勫畬鏁存€с€丱utputs 鐨勫彲楠岃瘉鎬с€傛鏌?AI 濂楄瘽锛堣繃浜庢硾娉涚殑鎻忚堪锛夈€?  杈撳嚭锛歚Sampled [N/N pass] | Quality Issues [N] | VERDICT: APPROVE/REJECT`

- [x] F3. **QA 鎵ц** 鈥?`unspecified-high`
  浠?Task 1 鍒?Task 10锛屾墽琛屾墍鏈?QA 鍦烘櫙銆傞獙璇?OpenSpec CLI 鍙敤銆丼KILL.md 瀹屾暣鎬с€乣.agents/` 鍏煎鎬с€傝瘉鎹繚瀛樺埌 `.omo/evidence/`銆?  杈撳嚭锛歚Scenarios [N/N pass] | Evidence [N files] | VERDICT: APPROVE/REJECT`

- [x] F4. **鑼冨洿蹇犺瘹搴︽鏌?* 鈥?`deep`
  閫愪换鍔℃鏌?diff锛歍ask 1-4 鍙秹鍙?OpenSpec 瀹夎鍜?PS 绛栫暐锛屼笉鐮村潖 `.agents/`锛汿ask 5-10 鍙ˉ鍏?鏂板 Skill锛屼笉淇敼鍏朵粬浠ｇ爜銆傛娴嬭法浠诲姟姹℃煋銆?  杈撳嚭锛歚Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT: APPROVE/REJECT`

---

## Commit Strategy

| 鍚堝苟缁?| Task | Message | 鑼冨洿 |
|--------|------|---------|------|
| 1 | 1, 2 | `chore(env): fix npm execution policy for OpenSpec install` | 鐜淇 |
| 2 | 3, 4 | `chore(openspec): initialize and configure OpenSpec SDD` | openspec/ + .opencode/ |
| 3 | 5 | `feat(skills): add skill quality standard and template` | TEMPLATE.md |
| 4 | 6 | `feat(skills): complete 8 STUB skills batch A` | 8 涓?SKILL.md |
| 5 | 7 | `feat(skills): complete 8 STUB skills batch B` | 8 涓?SKILL.md |
| 6 | 8 | `feat(skills): enhance 7 PARTIAL skills with Outputs and Steps` | 7 涓?SKILL.md |
| 7 | 9 | `feat(skills): add 7 missing core skills per AI Project OS` | 7 涓柊 SKILL.md |
| 8 | 10 | `chore(skills): update index and verify all 30 skills` | .agents/README.md |

---

## Success Criteria

### 楠岃瘉鍛戒护
```bash
cmd /c openspec --version        # 棰勬湡: v0.15.0+
cmd /c openspec list             # 棰勬湡: 绌?changes 鍒楄〃锛屾棤閿欒
openspec validate                # 棰勬湡: 閫氳繃

# Skills 瀹屾暣鎬ф鏌ワ紙PowerShell锛?$skills = Get-ChildItem .agents/skills/*/SKILL.md
$skills | ForEach-Object {
    $c = Get-Content $_.FullName -Raw
    $pass = ($c -match "Purpose") -and ($c -match "When to use") -and ($c -match "Inputs") -and ($c -match "Outputs") -and ($c -match "Steps") -and ($_.Length -ge 1KB)
    Write-Output "$($_.Directory.Name): $(if($pass){'PASS'}else{'FAIL'})"
}
```

### 鏈€缁堟鏌ユ竻鍗?- [x] OpenSpec CLI 宸插畨瑁呬笖鍙繍琛?- [x] `openspec/` 椤圭洰鐩綍宸插垵濮嬪寲
- [x] `.agents/` 鏈 OpenSpec 瑕嗙洊
- [x] 30 涓?SKILL.md 鍏ㄩ儴鍖呭惈瀹屾暣 5 绔犺妭
- [x] 30 涓?SKILL.md 鍏ㄩ儴 鈮?1KB
- [x] 30 涓?SKILL.md 鍏ㄩ儴鍖呭惈 Outputs 绔犺妭
- [x] 0 涓?Skill 澶勪簬 STUB 鐘舵€?- [x] `.agents/README.md` 绱㈠紩鍖呭惈鍏ㄩ儴 30 涓?Skill
- [x] `.agents/skills/TEMPLATE.md` 浣滀负璐ㄩ噺鏍囧噯宸插畾涔?
