/* 占位实现，用于在 macOS 26+ 上满足对已移除的 AGL framework 的链接。
 * AGL 已废弃，Qt/VTK 仍会请求链接，此 stub 仅用于通过链接阶段。 */

#ifdef __APPLE__
void aglStubDummy(void) {}
#endif
