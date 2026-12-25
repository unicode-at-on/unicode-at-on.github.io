# 中國海字集字碼表

中國海字集是 DOS 時代流行的 Big5 造字集，也是 UAO 字碼排列的底子。`csws.csv` 列出它的 5747 個碼，以及同一個碼在 UAO 2.50 裡放的字。

檔案是 UTF-8 編碼，可用 Excel 開啟。

`CSWSMIN.TTE` 是中國海字集的明體造字檔（1996-11-09 的版本，比 1997 年版多了一些帶點的標題數字），上述每個碼都有字形。字形放在 Unicode 造字區，也就是 Windows 造字的位置（例如 FB41 的「冚」在 U+E09E），不是 CSV 裡的 Unicode。

| 欄位 | 內容 |
|---|---|
| Big5 | Big5 碼 |
| 類別 | 漢字或符號 |
| 中國海 Unicode | 對應的 Unicode。逗號分開的是可以互相替代的幾個碼，空格分開的是要連在一起用的組合。`utc-`、`u2ff0-` 等開頭的是其他編號，不是 Unicode 碼。沒有對應時留空 |
| 中國海字 | 文字。`{41}`、`【例】` 這類是圖形的文字描述，⿰ 開頭的是字形組合方式。沒有資料時留空 |
| UAO 2.50 | 相同：對應沒有變；改放：換成別的字；空著：仍在造字區 |
| UAO Unicode、UAO 字 | 同一個 Big5 碼在 UAO 2.50 的對應 |

| | 相同 | 改放 | 空著 |
|---|---|---|---|
| 漢字 | 3459 | 15 | 132 |
| 符號 | 640 | 1408 | 93 |

## 來源

Big5 碼、Unicode 對應與文字描述整理自「中文編碼網頁」（code.web.idv.hk，網域已失效）的[漢字部分](https://web.archive.org/web/20211112181821/http://code.web.idv.hk/charset/csws1.php?i=1)與[符號部分](https://web.archive.org/web/20211112182129/http://code.web.idv.hk/charset/csws2.php?i=1)，UAO 的部分由 2.50 版字碼表產生。

字型由中國海公司製作。據 Witch Five 說明，該公司後來已宣告放棄權利（public domain）。找到原始宣告的人，歡迎到 Issues 提供。

本資料夾不在 CC0 授權範圍內。
