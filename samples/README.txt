素材来源说明（samples/）
========================

本目录是测试素材的原始文本，可以自由组合成对比用例：
    TextSim.exe ..\samples\gutenberg_1984_ch1.txt ..\samples\chinadaily_secondhand.txt

所有文本均为网上公开来源，仅用于本课程研讨的测试，未做再分发。


1. gutenberg_1984_ch1.txt
   来源：Project Gutenberg Australia，eBook No. 0100021《Nineteen eighty-four》
         https://gutenberg.net.au/ebooks01/0100021.txt
   作者：George Orwell（1903—1950）
   说明：摘录第一章开头，约 370 词。该书在澳大利亚已进入公有领域
         （作者逝世逾 70 年）；在中国大陆按"作者终身加 50 年"亦已到期。

2. gutenberg_1984_later.txt
   来源：同上，取后半部分一段，约 255 词。
   说明：用来与上一段构成"同作者、不同内容"的对照。

3. chinadaily_secondhand.txt
   来源：China Daily，2026-11-27
         "Reporter's log | The past, present and future of thrift shame in Europe"
         https://www.chinadaily.com.cn/a/202611/27/WS6b086eefe4b03ebf8519ee56.html
   说明：手工摘录正文约 430 词，去掉了网站导航、图片链接和分享按钮。
         版权归 China Daily 所有，仅作课程测试用。


处理方式
--------
统一转成 ASCII（弯引号→直引号，破折号→连字符，é 之类的重音字符→基本字母），
按 78 列硬折行，段落之间留一个空行。
处理脚本仅保留在作者本机，未随仓库分发；仓库中保存的是处理后的文本，可直接使用。
