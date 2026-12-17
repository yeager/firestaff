#!/usr/bin/env python3
"""Check private System Card 3 bytes used by cold save and CD projections."""
import hashlib
import os
from pathlib import Path

SPANS = [
    (0xe00f,0xe012,"61b26bb1d2a298d3feba35b60ad338799cb27d7cec0393d6680d3126b4831f61"),
    (0xebec,0xec06,"a87395f60027531ec71c93b033249555b0239ee57090c849985259f6bf63674b"),
    (0xea79,0xeabe,"3c1178486296272cab41d0911d7d41d96b8e968af346275c5437a7bc28441b8e"),
    (0xe04e,0xe051,"be7653bad74c5b1cc275c4daded2d5d564677789df48c262cdfcd88171105a61"),
    (0xe069,0xe06c,"a74b3f68f4f60834ceb600f5a9422aeeca0e01b417019b3ea1628d03338914f3"),
    (0xe267,0xe292,"aefb3a22813226e81aed92796741ac9480590147a196af3add9ced61413c6060"),
    (0xe054,0xe057,"213531c35b933e39a79ac9850260df227f031bba67acb6f0aec9bb6293aa40af"),
    (0xf8e3,0xf955,"352a41ec0209ab628d53312daec5d83ce932d51a82cf30930dcddac2586c23f0"),
    (0xfa1a,0xfa72,"c0492ee6eeba4ab75c7658675ab95157f780d785974932b8c2e52b8e29a06206"),
    (0xfb96,0xfbfc,"9034aaa75d2c35b2e9e59f3458986bcdff26c4cf496fed9a8dec38cd7dcb84bd"),
    (0xfc32,0xfc7f,"14b92e4f8174d598d9834d502f9a5b1b2d19766367f91798da773cb8ee206330"),
    (0xfc7f,0xfcd3,"724a967cb7de2805ff3c73a39c64f52ffcd9d04c0434685b402ed870cce6eb41"),
    (0xfd7b,0xfd97,"e5791b6f6bd23199e912089eb23e5dd072a1816de171944ea9611f68e0d24aa4"),
]
def main():
    path=os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    data=Path(path).read_bytes()
    if len(data)!=262656 or hashlib.md5(data).hexdigest()!="ff1a674273fe3540ccef576376407d1d":
        raise ValueError("Unexpected System Card 3 identity")
    for lo,hi,digest in SPANS:
        if hashlib.sha256(data[512+lo-0xe000:512+hi-0xe000]).hexdigest()!=digest:
            raise ValueError(f"Unexpected BIOS span {lo:04x}")
    print("PASS: authentic System Card 3 cold save and CD spans")
    return 0
if __name__=="__main__":
    raise SystemExit(main())
