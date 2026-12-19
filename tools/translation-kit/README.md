# Aozora Item Extractor · Translation Kit 1.0.9

Copy AozoraItemExtractor_en.txt and edit only the text after each tab. Keep {count}. See Key-Reference.csv for English and Chinese examples. Use Node.js to check a translation or fill missing entries from English into a new MO2 folder.

复制英文模板，只修改制表符右侧的文本，保留 {count}。中英文对照见 Key-Reference.csv。用 Node.js 执行第一条命令检查译文，第二条命令从英文补齐缺词并生成 MO2 目录。已有文件不会被覆盖。

```
node check.cjs ru translated.txt
node check.cjs ru translated.txt output
```

Use the active Fallout4.ini [General] sLanguage suffix. Install loose files under Interface/Translations and restart the game. The menu reads the installed _en.txt first, then the language override. Missing or blank values retain the base text. UTF-8 works in the custom menu. Ship complete UTF-16LE BOM tables for MCM. Launcher names require separate ESP translation.

按当前配置的 sLanguage 命名，散装安装到 Interface/Translations 后重启游戏。界面先读取实际安装的英文表，再叠加游戏语言。缺失或空白项沿用基础表。自定义界面支持 UTF-8，MCM 请提供完整 UTF-16LE BOM 表。启动物品及效果名需另译 ESP。

| sLanguage | File / 文件 |
|---|---|
| en | AozoraItemExtractor_en.txt |
| cn | AozoraItemExtractor_cn.txt |
| ru | AozoraItemExtractor_ru.txt |
| de | AozoraItemExtractor_de.txt |
| fr | AozoraItemExtractor_fr.txt |

For pt-BR the order is en → pt → pt-br. For zh-CN it is en → cn → zh-cn. Overriding _en.txt changes the fallback.
覆盖 _en.txt 会改变回退语言。简中补丁同时覆盖 en 和 cn，请勿与其他覆盖 en 的补丁混装。
