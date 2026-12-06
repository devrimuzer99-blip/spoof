# 07 - Windows identity

Not everything is hardware. Windows also carries identifiers that describe the
installation rather than the machine, and several of them survive a hardware
change.

## What the product changes

| Value | Location | Notes |
| --- | --- | --- |
| `MachineGuid` | `HKLM\SOFTWARE\Microsoft\Cryptography` | classic install identifier |
| `ProductId` | `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion` | re-formatted, keeps its grouping |
| `InstallDate`/`InstallTime` | same key | kept consistent with each other |
| `SQMClient\MachineId` | `HKLM\SOFTWARE\Microsoft\SQMClient` | telemetry identifier |
| `DigitalProductId` | `...\CurrentVersion` | re-seeded |
| Machine SID | `SAM\Domains\Account` | needs SYSTEM |

## The machine SID problem

The local machine SID (`S-1-5-21-a-b-c`) lives in the SAM hive. That hive is not
readable - let alone writable - by an administrator: only SYSTEM can open
`HKLM\SAM\SAM\Domains\Account`.

The product creates a one-shot scheduled task running as SYSTEM, does the work
inside it, and deletes the task:

```text
FeloniousSpoofer.exe machinesid random
   -> schtasks /create ... /ru SYSTEM
   -> worker reads SAM\Domains\Account\V, saves it to msid.bak,
      rewrites the domain SID and reads the value back,
      writes a result file
   -> schtasks /delete
```

The domain SID is the last `S-1-5-21` structure in the `V` value. Only the three
sub-authorities change.

### Account / profile sync

After the domain SID dword triplet is written, the SYSTEM worker rewrites every
local account SID in `Users\<RID>\V`, patches built-in and account alias member
records, and renames matching `ProfileList` keys so the profile path follows the
new SID. Without that step, the old “domain only” re-seed broke administrator
membership and UAC after reboot even though profiles still existed.

The worker never trusts a write it has not read back. It re-reads `V` and
compares every byte outside the twelve it changed; if the comparison fails, the
operation is reported as failed and `msid.bak` is still available for restore.
`machinesid check` should show every account SID matching the live domain prefix
after a successful apply. A non-zero “differing” count means sync failed or an
older build left the machine inconsistent—run `restore` or re-apply.

## Consistency matters

`InstallDate` and `InstallTime` are two representations of the same moment. If
you change one and not the other, the install looks edited. The product derives
both from a single timestamp.

## What stays physical

- The Windows build and edition (`CurrentBuild`, `DisplayVersion`) - changing
  those changes how Windows describes itself, not who you are.
- Activation state.

Next: [verification and restore](08-verification-and-restore.md).
