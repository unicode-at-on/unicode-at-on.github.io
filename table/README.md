# UAO 2.50 字碼對照表

Unicode 補完計畫（Unicode At-on，UAO）2.50 版的 Big5 與 Unicode 對照。內容取自 2.50 版安裝程式的 `C_950.NLS`，並已由這些文字檔重建回 NLS，確認完全相同。

| 檔案 | 內容 |
|---|---|
| `uao250-b2u.txt` | Big5 → Unicode，19492 字 |
| `uao250-u2b.txt` | Unicode → Big5，19607 字 |
| `uao250.csv` | 合併成一張表，附文字、方向、是否為 UAO 新增或修改、原造字區碼。可用 Excel 開啟 |

檔案都是 UTF-8 編碼，`#` 開頭是註解。字數不含下面說明的特殊項目。

## 使用時要注意

- **兩個方向要分開查。** UAO 不是全部一對一：雙向 19026 字；只有 Big5 → Unicode 的 466 字，是幾個 Big5 碼對到同一個 Unicode 字；只有 Unicode → Big5 的 581 字，會轉成相近或相同的字。
- `uao250-u2b.txt` 後段有 51 個符號會轉成兩個英數字，例如 ㎇ 轉成 `GB`，這時的值不是 Big5 碼。
- 對照表只列雙位元組的字。0x00 ~ 0x7F 與 ASCII 相同。
- 「原造字區碼」是同一個 Big5 碼在微軟原廠 cp950 裡的 Unicode 造字區（PUA）碼。
- **FA40 ~ FA63 保留給使用者自己造字**（36 碼，U+E000 ~ U+E023）。當年討論區有人希望裝了 UAO 之後還能自造字，所以留下這一段。
- **A3E2 ~ A3FE 是 Big5 原本就保留的位置**（29 碼），造字程式也用不到。原廠 cp950 沒有定義這些碼，UAO 從 2.40 版起對到 U+F849 ~ U+F865，列在 `uao250-b2u.txt` 最後一段。
- **另有 225 個零散的碼還沒有放字**，維持原廠的造字區對應。這些都是中國海字集原本用過的位置（漢字 132 個、符號 93 個），大多是 U+FFFF 以內沒有對應的字。UAO 後來把一部分符號位置改放其他字，這些是剩下還沒用到的。其中 C8A5 ~ C8B0 曾經放過字，2.40 版因應 Big5-2003 改回造字區。
- FA40 ~ FA63 與這 225 碼都沒有列在對照表裡。

## 為什麼字碼順序看起來很亂

字是分批放進空位的：先沿用中國海字集的位置，再照 Unicode 順序填入日文與簡體漢字、香港字，最後哪裡有空就補哪裡。各區段的順序請看[文件](https://unicode-at-on.github.io/doc.html)，發展經過與當年的討論請看[物語](https://unicode-at-on.github.io/story.html)。中國海字集原本的字碼另外整理在 [`csws`](csws/)。

## 授權

對照表以 [CC0 1.0](LICENSE.txt) 釋出，可以自由使用，不需要註明出處。`csws` 資料夾除外。

本表不含任何字形或造字檔。造字區的碼位排列沿用中國海字集與櫻花輸入法等既有造字。

製作：Witch Five、but、Kii Ali

---

## English

Big5 ↔ Unicode mapping tables of Unicode At-on (UAO) 2.50, a Big5 extension covering Japanese kana and kanji, Simplified Chinese and more. UTF-8 text; `#` starts a comment. The two directions differ: some mappings are one-way, so use `uao250-b2u.txt` for decoding and `uao250-u2b.txt` for encoding. In the last part of `uao250-u2b.txt`, 51 symbols map to two ASCII characters rather than a Big5 code. Released under CC0 1.0.

The code order looks random because characters were added in batches into free positions. See [how the codes were assigned](https://unicode-at-on.github.io/doc.html#en).

## 日本語

Unicode 補完計画（Unicode At-on、UAO）2.50 の Big5 ↔ Unicode 対応表です。コードの並びが不規則に見える理由は、[こちら](https://unicode-at-on.github.io/doc.html#ja)で説明しています。
