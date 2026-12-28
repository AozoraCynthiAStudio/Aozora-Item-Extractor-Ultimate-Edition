# 汉化补丁

translations/AozoraItemExtractor_en.txt 与 cn.txt 是 UTF-16LE BOM 翻译表。
中文覆盖补丁同时提供 en/cn 表，适用于 sLanguage=en 配合中文字体及 cn 环境。
功能、操作、搜索、空列表、数量弹窗、MCM、气泡全部汉化。
品牌和主标题保留英文，但仍有动态翻译键；插件文件名和物品名来自原始数据。
补丁以同名 ESP 覆盖，仅改启动物品及效果的 FULL 显示名，不修改表单ID、脚本属性或其他数据。
中文字体由游戏语言环境提供，不在补丁内嵌入第三方中文字体。

1.0.9 起，自定义菜单依次加载已安装的 en 基础表和游戏语言表，缺失或空白译文沿用基础表。允许 UTF-8 和 UTF-16LE BOM 散装文件。MCM 仍需完整 UTF-16LE BOM 表。打包脚本同时生成独立 Translation Kit，详见 tools/translation-kit/README.md。

v1.1.0 的翻译工具包含 81 个键，新增 $AIE_MCM_ICON_FUSION，并更新 $AIE_MCM_ICON_SOURCE_HELP。升级旧版翻译时，可用本版工具校验和补齐缺失条目。
