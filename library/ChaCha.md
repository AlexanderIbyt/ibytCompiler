# ChaCha

**Encrypt and protect against changes: ChaCha20 and Poly1305 as one sealed box (AEAD, RFC 8439).**

## Include

```
import <ChaCha.ibyt>
```

## Overview

```text
Seal   encrypts data and appends a 16 byte tag.
Open   checks the tag and decrypts only when all is right. Carry = 1: genuine. Carry = 0: forged or damaged.
Crypt  the bare cipher (encrypts and decrypts alike), without a tag.
Wipe   clears what the last call left in the module.
Key: 32 bytes. Nonce: 12 bytes, never twice with the same key (for example a counter).
Associated data: stays readable but is protected by the tag. Set chaPub64.AadPtr and chaPub64.AadLen before (0 = none).
Speed: the cipher uses SSE2 (every x86-64 processor; ibyt_bare and ibytBMS have it switched on). The caller's
  xmm registers are restored.
Limits: one call at a time (Poly1305 keeps its state in the module). Copies of the key can stay on the stack.
```

## Methods

| Method | Preparation | Task |
|---|---|---|
| `ChaCha.Seal(_, keep base, keep temp, keep work, item, admin)` | `$base@Key, $temp@Nonce, $work@Length, $item@Plain, $admin@Out` | Out gets Length + 16 bytes |
| `ChaCha.Open(_, keep base, keep temp, keep work, item, admin)` | `$base@Key, $temp@Nonce, $work@Length, $item@Sealed, $admin@Plain` | Length without the tag |
| `ChaCha.Crypt(_, keep base, keep temp, keep work, keep value, item, admin)` | `$base@Key, $temp@Nonce, $work@Length, $value@Counter, $item@In, $admin@Out` | bare cipher |
| `ChaCha.Wipe()` | | clear the module |

Plain and Out (Sealed and Plain) may be the same place.
