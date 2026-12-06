#pragma once
#include <cstdint>
#include <string>

/* ci.dll!g_CiOptions.
 *
 * The option dword is the only writable, build-stable target reachable from a
 * plain kernel memcpy: the ci image text is read-only, so the registry write
 * used by the btfilter backend cannot touch code.  Zero means "no driver
 * signature enforcement", which lets NtLoadDriver accept an unsigned image.
 *
 * The address is recovered from the *on-disk* copy of ci.dll: the DSE enable
 * path contains "or eax,6" immediately before the store that writes the
 * options dword, which locates the global without any read primitive. */
namespace ci
{
	/* Fallback locator: the "or eax,6" enable sequence and the store after it
	 * resolve the policy-state dword (CiPolicy+0x10 on 24H2, live value 0x1).
	 * That word is *not* the boot options: do not write 0x16 there, PatchGuard
	 * checks the section. Kept for diagnostics; write paths use
	 * locate_boot_options. */
	uint64_t locate_options( );

	/* Resolve the options dword ntoskrnl hands to CiInitialize.  The export
	 * copies its first argument into the CiPolicy section, so read the store
	 * inside CiInitialize that targets that section: on 24H2 it is
	 * "mov [ci+53004h], r13d" and holds the option bits (0x16 retail). */
	uint64_t locate_boot_options( );

	/* The boot-options dword lives in a writable CI data section: "CiPolicy"
	 * on Windows 11 24H2+, "PAGEDATA" on many Windows 10 retail builds.
	 * locate_boot_options scans CiInitialize (and all code) for stores into
	 * that section; only the options dword is patched at runtime. */
	struct region
	{
		uint64_t base;
		uint32_t size;
	};

	bool locate_policy( region* out );

	/* Name of the PE section used for policy data on this machine (diagnostics). */
	std::string policy_section_name( );

	/* Restore value used after the load.  0x16 is the retail default; see
	 * kd2.cfg option ci_options_restore. */
	uint32_t restore_value( );
}
