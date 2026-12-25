# 中國海字集字碼表

中國海字集是 DOS 時代流行的 Big5 造字集，也是 UAO 字碼排列的底子。`csws.csv` 列出它的 5747 個碼，以及同一個碼在 UAO 2.50 裡放的字。

檔案是 UTF-8 編碼，可用 Excel 開啟。

`CSWSMIN.TTE` 是中國海字集的明體造字檔（1996-11-09 的版本，比 1997 年版多了一些帶點的標題數字），上述每個碼都有字形。字形放在 Unicode 造字區，也就是 Windows 造字的位置（例如 FB41 的「冚」在 U+E09E），不是 CSV 裡的 Unicode。

| 欄位 | 內容 |
|---|---|
| Big5 | Big5 碼 |
| 類別 | 漢字或符號 |
| 中國海 Unicode | 對應的 Unicode。逗號分開的是可以互相替代的幾個碼，空格分開的是要連在一起用的組合。`utc-`、`u2ff0-` 等開頭的是其他編號，不是 Unicode 碼。沒有對應時留空 |
| 中國海字 | 文字。`{41}`、`【例】` 這類是圖形的文字描述，⿰ 開頭的是字形組合方式，Unicode 還沒收，或剛收、多數電腦還沒有字型的字用這種寫法。沒有資料時留空 |
| UAO 2.50 | 相同：對應沒有變；改放：換成別的字；空著：仍在造字區 |
| UAO Unicode、UAO 字 | 同一個 Big5 碼在 UAO 2.50 的對應 |

| | 相同 | 改放 | 空著 |
|---|---|---|---|
| 漢字 | 3459 | 15 | 132 |
| 符號 | 640 | 1408 | 93 |

## 來源

Big5 碼、Unicode 對應與文字描述整理自「中文編碼網頁」（code.web.idv.hk，網域已失效）的[漢字部分](https://web.archive.org/web/20211112181821/http://code.web.idv.hk/charset/csws1.php?i=1)與[符號部分](https://web.archive.org/web/20211112182129/http://code.web.idv.hk/charset/csws2.php?i=1)，UAO 的部分由 2.50 版字碼表產生。9645、A047 的 Unicode 碼（擴展 J 區）是 2026 年 12 月另外補上的。

字型由中國海公司製作，出自該公司發行的「中國海字集明體PD版」安裝檔 `china_sea_PD.exe`（SHA-256 `f5ff88e7c9b9f2cb1c19222b6b7ce3cbb53381f8533bc913dfe8d916187f08a1`），目前可在 [Worren 的網頁](https://worren.net/works/prg/win/vb/china_sea_input/)取得。安裝檔內的 `CSWSMIN.TTE` 與這裡的檔案完全相同（MD5 `8ac30d683e2062795b8f0d4f37e8b941`）。

- 安裝畫面寫著「歡迎您使用《中國海字集明體PD版》」，同時標示「Copyright 1998 ChinaSea Computer Inc.  All Rights Reserved.」。安裝檔內的日期是 1999-06-07。
- [輕鬆輸入法之家](https://eshensh.net/ez/csw/index.html)也稱它為「中國海字集明體PD版」，並提供新系統可用的修復版。
- 「PD版」是中國海公司自己標示的名稱，只含明體；收費的楷體、黑體不在這裡。安裝檔沒有另附授權條文，找到相關公告的人，歡迎到 Issues 提供。

本資料夾不在 CC0 授權範圍內。
