#include "h3hd.h"

bool patch(uint32_t addr, const void* bytes, size_t n)
{
	DWORD old;
	if (!VirtualProtect((void*)addr, n, PAGE_EXECUTE_READWRITE, &old)) return false;
	memcpy((void*)addr, bytes, n);
	VirtualProtect((void*)addr, n, old, &old);
	FlushInstructionCache(GetCurrentProcess(), (void*)addr, n);
	return true;
}

void* hook(uint32_t addr, void* to, int len)
{
	static uint8_t* pool = (uint8_t*)VirtualAlloc(nullptr, 65536, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
	uint8_t* t = pool;
	pool += len + 5;
	memcpy(t, (void*)addr, len);
	t[len] = 0xe9;
	*(int32_t*)(t + len + 1) = int32_t(addr + len) - int32_t(t + len + 5);
	uint8_t j[16] = { 0xe9 };
	*(int32_t*)(j + 1) = int32_t(to) - int32_t(addr + 5);
	for (int i = 5; i < len; i++) j[i] = 0x90;
	patch(addr, j, len);
	return t;
}

// in front of whatever is there: another mod's jump, or the function itself if it starts as compilers make them
void* hook_over(uint32_t addr, void* to)
{
	const uint8_t* p = (uint8_t*)addr;
	if (*p == 0xe9) {
		void* was = (void*)(addr + 5 + at<int32_t>(addr + 1));
		const int32_t rel = (int32_t)to - int32_t(addr + 5);
		patch(addr + 1, &rel, 4);
		return was;
	}
	if (p[0] != 0x55 || p[1] != 0x8b || p[2] != 0xec) return nullptr;
	if (p[3] == 0x83 && p[4] == 0xec) return hook(addr, to, 6);
	if (p[3] == 0x81 && p[4] == 0xec) return hook(addr, to, 9);
	if (p[3] == 0x6a && p[5] == 0x68) return hook(addr, to, 10); // (push -1, its exception handler)
	if (p[3] == 0x8b && p[4] == 0x45) return hook(addr, to, 6); // (mov eax, one of its arguments)
	return nullptr;
}

bool import_over(const char* mod, const char* name, void* to, void** old)
{
	char* b = (char*)GetModuleHandleA(mod);
	if (!b) return false;
	const DWORD d = ((IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew))->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
	for (auto* i = (IMAGE_IMPORT_DESCRIPTOR*)(b + d); d && i->Name; i++)
		for (DWORD k = 0; const DWORD n = i->OriginalFirstThunk ? ((DWORD*)(b + i->OriginalFirstThunk))[k] : 0; k++)
			if (!(n >> 31) && !strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b + n))->Name, name)) {
				auto* slot = b + i->FirstThunk + k * 4;
				if (old) *old = *(void**)slot;
				return patch((uint32_t)slot, &to, 4);
			}
	return false;
}

void iat(uint32_t slot, void* to, void** old)
{
	if (old) *old = at<void*>(slot);
	patch(slot, &to, 4);
}
