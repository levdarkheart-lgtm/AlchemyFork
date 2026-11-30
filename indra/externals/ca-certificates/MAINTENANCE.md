# CA bundle maintenance — 2026-11-30 (PPD-690, issue #34)

This change removes one expired public trust anchor from the existing bundle.
It adds no certificates. All remaining 120 PEM certificate blocks are
byte-identical and retain their original order. It does not change the viewer's
certificate parser, validity, chain, hostname, cryptographic or trust checks.

| Action | Certificate | SHA-256 of DER | Reason |
| --- | --- | --- | --- |
| Remove | Entrust Root Certification Authority; serial `456B5054` | `73c176434f1bc6d5adf45b0e76e727287c8de57616c1e6e6141a2b2cbc7d8e4c` | Expired at `2026-11-27T20:53:42Z`; confirmed against the original PEM with OpenSSL. |

The removed root's validity starts at `2006-11-27T20:23:42Z`. Mozilla lists this
same fingerprint in its [2026 Websites Trust Bit Removals](https://wiki.mozilla.org/CA/Root_CA_Lifecycles).
The older [Entrust distrust transition](https://bugzilla.mozilla.org/show_bug.cgi?id=1922387)
is additional provenance, not a new viewer policy implemented by this change.

The original bundle was generated on 2026-05-30 by `mk-ca-bundle.pl` 1.33.
Its source certdata SHA-256, retained in the bundle header, is
`77130ef91213772844561fbd3aa31d413b25c2ac7f576fea3bc3bbff7ef93489`.
The whole original bundle SHA-256 is
`8d8a968a7a70549b2ca68350e6a2f172b77743c3aba158a35990611b7c3d6ea9`;
the maintained bundle SHA-256 is
`8121e2c3af6a10dce9f515ee55bb929d38eecb8b0c4de8f2638bcfa9dd174b68`.

## Upstream comparison, not adopted

The official [curl CA extraction page](https://curl.se/docs/caextract.html)
reported 118 roots in its 2026-11-05 bundle. Its PEM format does not preserve
all browser trust constraints, so a wholesale refresh is a separate trust
decision. For an immutable comparison, Mozilla's release ref was resolved to
`33d569888c777e03a147c8318550602589eca55d` and
[that commit's certdata.txt](https://raw.githubusercontent.com/mozilla-firefox/firefox/33d569888c777e03a147c8318550602589eca55d/security/nss/lib/ckfw/builtins/certdata.txt)
was downloaded over verified HTTPS. The downloaded file's SHA-256 is
`3ec2b4d240dc12c747eaf450061db84af757c483bbda302f9e29ceb5d70be510`.

The existing local `mk-ca-bundle.pl -n -m -t -f` extracted 118 SERVER_AUTH trust
anchors from that input (51 skipped). The expired Entrust fingerprint was
absent. Compared with the original 121-root bundle, that separate extraction
would add four and remove seven roots. Those broader changes are not applied
here; existing Second Life and OpenSim trust anchors are otherwise preserved.
The extracted comparison bundle's SHA-256 is
`75c378e54d09c66d2dba2ff907a232b3288b59ad776e1514f46acbd96db37afb`.

## Regression checks and retained evidence

The existing native viewer certificate suite loads the actual shipped bundle,
checks all120 certificates at the fixed maintenance date2026-11-30T00:00:00Z,
and retains its ASN.1 UTC/generalized-time and malformed-date controls:

```sh
tools/metal/build.sh test -V -R 'llsechandler_basic_test$'
```

The investigation's independent fixed-date census parsed120 certificates, with
no expired/future certificates or duplicates. The original-to-maintained PEM
comparison finds zero additions, the single removal above and120 byte-identical
retained roots in the same order. Eleven offline controls covered actual expired,
malformed, duplicate and missing-tool inputs. Those temporary audit programs and
their exclusive tests are preserved privately and excluded from the production
branch at the owner's request. The existing native regression remains in source.

Native certificate tests pass823 assertions in13 cases. Independent clients with
the explicit maintained bundle accept public login.agni.lindenlab.com and
secondlife.com endpoints and reject the deliberate wrong-hostname control.
Owner-tested69722/69733 login/travel and normal shutdown complete successfully;
exact identities, commands and limits are retained in the issue34 ledger.

The viewer already rejects expired roots while loading its certificate store.
This maintenance removes the redundant startup warning. It does not establish a
previous endpoint TLS failure or attribute asset HTTP403 responses to it.
