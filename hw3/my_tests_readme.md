# HW3 自製測資（test6 ~ test16）

## 使用方式

把 `test/` 裡的檔案放進作業的 `test/` 資料夾，`run_my_tests.sh` 放在 `main` 旁邊：

```bash
chmod +x run_my_tests.sh
make
./run_my_tests.sh          # 跑全部
./run_my_tests.sh 8 14     # 只跑 test8、test14
```

輸出會存在 `out/testN.out`。

這些測資**沒有官方標準答案**。下面列的是每個 task 的回傳值和 Adder 的總和（跟排程順序無關，一定要對），以及不受時間影響的測資的預期執行順序。

## 測資列表

| 測資 | 設定 | 測什麼 | SIGTSTP |
|---|---|---|---|
| test6 | 1 worker、ts 100 | 四種 type 各一個，不切換；Adder 的 join 都是已完成 | 無 |
| test7 | 4 worker、2 task、ts 100 | worker 比 task 多、idle worker 被跳過 | 無 |
| test8 | 2 worker、ts 100 | Adder 依賴 Adder、join 被 block、return 喚醒 waiting task | 無 |
| test9 | 1 worker、ts 100 | Adder 的 a == b、join 時 target 還沒開始 | 無 |
| test10 | 1 worker、ts 100 | 三個 task 同時等同一個 target，喚醒順序 | 無 |
| test11 | 3 worker、ts 1 | 頻繁 SIGALRM | 無 |
| test12 | 16 worker、16 task、ts 2 | 上限、Adder 鏈 | 無 |
| test13 | 1 worker、ts 2 | 只有一個 worker 時 SIGALRM 切回自己 | 無 |
| test14 | 2 worker、ts 100 | SIGTSTP 改成 low、high 優先 | 1.5s、2.5s |
| test15 | 1 worker、ts 2 | SIGTSTP 和 SIGALRM 同時 pending | 1.5s、3.5s |
| test16 | 1 worker、ts 100 | 參數上限：Fib(30)、Fact(10)、Prime(25)，約 65 秒 | 無 |

## 每個 task 的回傳值

| 測資 | task 0, 1, 2, … 的回傳值 |
|---|---|
| test6 | 5, 120, 11, 16 |
| test7 | 24, 3 |
| test8 | 40, 35, 5, 24, 11 |
| test9 | 256, 128, 8, 120 |
| test10 | 6, 9, 6, 6, 3 |
| test11 | 5, 120, 11, 2, 6, 125 |
| test12 | 21, 720, 13, 1, 1, 2, 1, 2, 3, 2, 6, 5, 741, 754, 1508, 2 |
| test13 | 5, 6 |
| test14 | 5, 120, 5, 2 |
| test15 | 8, 24, 7 |
| test16 | 832040, 3628800, 97 |

## 預期執行順序（只列不受時間影響的測資）

**test6**：Worker 0 依序跑完 task 0、1、2。task 3 的兩個 join 都立即繼續，印出 `target#0 + target#2 = 16`。

**test7**：Worker 0 拿 task 0，Worker 1 拿 task 1，Worker 2、3 idle。Worker 0 跑完 task 0（4 步）後 return，從 Worker 1 開始切換 → Worker 1 跑完 task 1 → 全部 idle → 結束。

**test8**：
1. 開始：W0 拿 task 0，W1 拿 task 1，ready = [2, 3, 4]
2. W0：task 0 等 #1 → 進 waiting，W0 拿 task 2 → 切換到 W1
3. W1：task 1 等 #3 → 進 waiting，W1 拿 task 3 → 切換到 W0
4. W0 跑完 task 2（Fib 5）→ return，沒人在等 #2 → W0 拿 task 4 → 切換到 W1
5. W1 跑完 task 3（Fact 4）→ return，喚醒 task 1 → W1 拿 task 1 → 切換到 W0
6. W0 跑完 task 4（Prime 5）→ return → W0 idle → 切換到 W1
7. W1：task 1 印等 #4，立即繼續 → `target#3 + target#4 = 35` → return，喚醒 task 0 → W0 拿 task 0 → 切換到 W0
8. W0：task 0 印等 #2，立即繼續 → `target#1 + target#2 = 40` → 全部完成

**test9**：task 0 等 #1 → task 1 等 #2 → 跑完 task 2（喚醒 task 1，排在 task 3 後面）→ 跑完 task 3 → task 1：`target#2 + target#3 = 128` → 喚醒 task 0：`target#1 + target#1 = 256`。task 0 第二次 join 的 waiting 訊息印的也是 `target#1`。

**test10**：task 0、1、2 依序進 waiting queue（都在等 #4）→ 跑完 task 3 → 跑完 task 4，依序喚醒 0、1、2 → task 0：`target#4 + target#4 = 6` → task 1：`target#4 + target#3 = 9` → task 2：`target#4 + target#4 = 6`。

## 跟時間有關的測資：檢查重點

- **test11、test12**：每次 `Caught SIGALRM` 之後，接手的是「下一個有 task 的 worker」，而且 SIGALRM 不會把 task 放回 queue。最後要印出 all completed 訊息。
- **test13**：約 2 秒時印 `Caught SIGALRM`，切換後還是 Worker 0 繼續跑同一個 task（目前的 worker 最後檢查）。
- **test14**：約 2 秒時 W0 的 task 0 收到 SIGTSTP → 變成 low，W0 改拿 task 2；約 3 秒時 W1 的 task 1 變成 low，W1 改拿 task 3。task 0、1 要等 high queue 空了才會再被拿到。
- **test15**：約 2 秒時 SIGTSTP 和 SIGALRM 同時 pending → 只印 `Caught SIGTSTP`（task 0 → low，改跑 task 1）。下一次 yield（約 3 秒）才印 `Caught SIGALRM`。約 4 秒時 task 1 收到 SIGTSTP → low，排在 task 0 後面，改跑 task 2。
  這筆是在測邊界情況，如果機器很慢，時間誤差可能讓結果不同。
