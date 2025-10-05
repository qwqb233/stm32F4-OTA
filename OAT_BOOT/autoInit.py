# 该文件用于自动修改链接文件和cmake文件，添加noinit段，
# 在cubeMX生成代码后运行该脚本
# 需要在CMakeLists.txt中添加以下代码：
'''
set_property(
		SOURCE ${LINKER_SCRIPT}
		PROPERTY LINK_OPTIONS "-Wl,--section-start=.noinit=0x20000000"
)
'''
# 在链接脚本中添加以下代码：
'''
.noinit (NOLOAD) :
  {
    _noinit_start = .;
    *(.noinit*)
    _noinit_end = .;
  } >RAM
'''

ld_path = "./STM32F407VETx_FLASH.ld"
ld_path_cp = "./STM32F407VETx_FLASH.ld.cp"
noinit_segment = [
        "  .noinit (NOLOAD) :\n",
        "  {\n",
        "    _noinit_start = .;\n",
        "    *(.noinit*)\n",
        "    _noinit_end = .;\n",
        "  } >RAM\n"
    ]
cmake_path = "./cmake/stm32cubemx/CMakeLists.txt"
cmake_segment = 'set_property(\n\t\tSOURCE ${LINKER_SCRIPT}\n\t\tPROPERTY LINK_OPTIONS "-Wl,--section-start=.noinit=0x20000000"\n)\n'

# 将noinit段添加到.bss段后面
# cube会生成错误的链接脚本，导致无法自动添加noinit段
def modify_ld_file():
    with open(ld_path, "r", encoding="utf-8") as f:
        lines = f.readlines()

    # 检查是否已经添加过noinit段
    for line in lines:
        if ".noinit" in line:
            print("noinit段已存在，跳过修改链接脚本")
            return
    
    # 找到.bss段的位置
    bss_index = -1
    for i, line in enumerate(lines):
        if ".bss" in line:
            bss_index = i
            break
    if bss_index == -1:
        print("未找到.bss段，无法添加noinit段")
        return
    print(f".bss段位置：{bss_index}")
    # 找到.bss段的结束位置
    # 第一个.bss是段的开始，  } >RAM是段的结束
    bss_end_index = -1
    for i in range(bss_index + 1, len(lines)):
        if "}" in lines[i] and ">RAM" in lines[i]:
            bss_end_index = i
            break
    if bss_end_index == -1:
        print("未找到.bss段的结束位置，无法添加noinit段")
        return
    
    bss_end_index += 1  # 在结束位置后面插入
    print(f".插入位置：{bss_end_index}")
    # 插入noinit段
    lines[bss_end_index:bss_end_index] = noinit_segment
    
    # 写回文件
    with open(ld_path, "w", encoding="utf-8") as f:
        f.writelines(lines)

# 采用复制临时文件的方式修改文件，防止cubeMX生成错误的链接文件
def modify_ld_file_cp():
    # 不添加判断，直接覆盖，需要修改直接修改.cp的备份文件
    with open(ld_path_cp, "r", encoding="utf-8") as f:
        lines = f.readlines()
    print("读取临时链接脚本文件")
    with open(ld_path, "w", encoding="utf-8") as f:
        f.writelines(lines)
    print("写入临时链接脚本文件")

def modify_cmake_file():
    # 读取文件检查是否已经添加过
    with open(cmake_path, "r", encoding="utf-8") as f:
        content = f.read()
        if "LINK_OPTIONS" in content and "--section-start=.noinit=0x20000000" in content:
            print("cmake文件已存在noinit段，跳过修改cmake文件")
            return
    # 直接在文件末尾追加
    print("在cmake文件末尾添加noinit段")
    with open(cmake_path, "a+", encoding="utf-8") as f:
        f.write("\n")
        f.write(cmake_segment)


if __name__ == "__main__":
    modify_ld_file_cp()
    modify_cmake_file()
    print("链接脚本和cmake文件修改完成")

