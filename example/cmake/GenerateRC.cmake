message(STATUS "===== cmake/GenerateRC.cmake Start =====")

file(WRITE "${GENERATED_RC}" "")
file(APPEND "${GENERATED_RC}" "1 RT_MANIFEST \"${MANIFEST_PATH}\"\n")
file(APPEND "${GENERATED_RC}" "301 ICON \"${APP_ICON_PATH}\"\n")
file(APPEND "${GENERATED_RC}" "302 RCDATA \"${BRIDGE_SCRIPT_PATH}\"\n")

# 递归获取 dist 目录下所有文件
# RELATIVE 参数使返回路径相对于 DIST_DIR
# 例如：
# assets/index.js
# index.html
file(GLOB_RECURSE DIST_FILES RELATIVE "${DIST_DIR}" "${DIST_DIR}/*")

# 用于生成资源 ID 与文件路径的映射文本
# 最终会写入 dist_map.txt
set(MAP_TEXT "")

# Windows 资源 ID 起始值
# 避免和其他资源冲突
set(ID 1001)

# 遍历所有 dist 文件
foreach (REL_PATH ${DIST_FILES})
    # 输出当前处理的文件（用于 CMake 构建日志）
    message("${REL_PATH}")

    # 向 Windows 资源文件 WindowsProject.rc 中追加一条资源定义
    # 格式：
    # <ID> RCDATA "file_path"
    #
    # 示例：
    # 1001 RCDATA "dist/index.html"
    # 1002 RCDATA "dist/assets/index.js"
    #
    # 这样所有前端资源都会被嵌入到 exe 的资源段中
    file(APPEND "${GENERATED_RC}" "${ID} RCDATA \"${DIST_DIR}/${REL_PATH}\"\n")

    # 构建资源 ID 与相对路径的映射
    # 格式：
    # 1001:index.html
    # 1002:assets/index.js
    #
    # 程序运行时可读取该映射，按 ID 从资源中加载文件
    string(APPEND MAP_TEXT "${ID}:${REL_PATH}\n")

    # 递增资源 ID
    math(EXPR ID "${ID} + 1")
endforeach ()

# 将资源映射写入 dist_map.txt
# 该文件本身也会被嵌入到资源中
file(APPEND "${DIST_MAP}" "${MAP_TEXT}")

# 计算 dist_map.txt 的 MD5，用作版本号
# 当前端 dist 内容变化时，MD5 会变化
# 程序可以通过该值判断是否需要重新释放资源
file(MD5 "${DIST_MAP}" DIST_HASH)

# 写入 dist_version.txt
file(WRITE "${DIST_VERSION}" "${DIST_HASH}")

# 将版本文件嵌入资源
# ID = 999
file(APPEND "${GENERATED_RC}" "999 RCDATA \"${DIST_VERSION}\"\n")

# 将资源映射文件嵌入资源
# ID = 1000
file(APPEND "${GENERATED_RC}" "1000 RCDATA \"${DIST_MAP}\"\n")

message(STATUS "===== cmake/GenerateRC.cmake End =====")
