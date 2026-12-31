# 局域网网页 · 浮岛

![横屏选集和手机首页](web-islands.jpg)

电脑上开启 KikoPlay 局域网服务，在同一可信网络的浏览器访问服务地址。根路径是新版，原页面仍在同一地址的 `/classic.html`。不要直接双击 HTML：播放列表、媒体和进度都来自同源接口。默认只需 `web/`，不需要额外常驻服务。

- 首页可以续播、选集；片库可以按片名、番剧或目录搜索。进度回写需要在电脑上开启“同步播放时间”。关闭或强杀浏览器时，最后一笔进度不保证送达。
- 鼠标单击或触屏双击播放/暂停；触屏单击收放控件。短按 → 快进 5 秒，按住 → 或长按触屏 400 毫秒临时加速，松开恢复。可选 1.5、2、3 倍或关闭。全屏和网页铺满时也可用鼠标长按。
- 弹幕列表可以按内容或发送者搜索，点击定位；按行设置的正则屏蔽仅在本浏览器生效。暂停时可以对照画面调节字号、速度、透明度和字幕保护。
- CC 可以切换同名外挂字幕，或在浏览器选择本地 ASS、SSA、SRT 文件。默认以文字显示，支持延迟、字号、位置、描边和颜色。浏览器的容器和音视频解码能力仍然适用，不做转码。全屏及方向锁取决于浏览器和设备。

## 选配：保留 ASS 样式

需要 Python 3.10+、[libass-wasm 4.1.0](https://www.npmjs.com/package/libass-wasm/v/4.1.0) 和可合法使用的 OpenType 字体（建议覆盖所需文字的 CJK 字体）。在仓库根执行，最后一个参数应为仓库外不存在的新目录：

```sh
npm pack --ignore-scripts libass-wasm@4.1.0
python tools/prepare_web_ass.py libass-wasm-4.1.0.tgz fallback.otf FONT-LICENSE.txt ../web-with-ass
```

将 `fallback.otf` 和 `FONT-LICENSE.txt` 换成实际字体和许可文件。脚本校验 npm 包，生成可替代 `web/` 的独立目录，不改现有安装。浏览器离线加载本地 Worker、WASM 和字体；初始化失败时回退文字。不随本仓分发第三方二进制。再分发生成目录前请检查字体许可、包内 `LICENSE`、`COPYRIGHT` 和依赖的源代码提供义务，见 [JavascriptSubtitlesOctopus](https://github.com/libass/JavascriptSubtitlesOctopus)。

## 选配：内封文字轨与桌面弹幕样式

使用 Python 3.10+，提取字幕另需 PATH 中的 `ffmpeg` 和 `ffprobe`。电脑端保存播放列表后，指定与列表一致的本地绝对路径，只导出愿意共享的文件。`--settings` 可省略；也可只传设置而不传媒体。

```sh
python tools/export_web_subtitles.py --settings settings.ini ../new-cache /absolute/path/episode.mkv
```

在私有的新目录检查输出，确认后才将其作为所用网页目录下的 `lan2-cache/` 提供。生成的字幕文本、轨道标题、语言和选定的弹幕样式会对可访问服务的人可见；目录名只是媒体标识，不提供访问控制。不要公开整个设置文件、片单、缓存或包含私人内容的网页目录。换片或改设置后重新生成，撤下影片时一并删除对应缓存。图片字幕不转换；不导出音视频。网页的“同步桌面设置”只读已导出的样式和过滤选项。

## 验证

安装 Edge、Python 3.10+、Playwright、Pillow 和带 libx264 的 FFmpeg 后，执行 `python -B tests/web/check_controls.py`。测试使用合成视频和临时回环接口，无需启动播放器。可分别在基础和选配目录检查：字幕加载和降级、切集、暂停调节、返回片库以及播放超过 15 秒后的进度回写。
