# 最終ベンチ結果

ASTro 上の SOM (Smalltalk dialect) インタプリタを、stock の AST tree
walker から **`make bench-aot` で SOM++ 全 12 ベンチ勝ち**まで持っていった
経緯の記録。

ベンチは `make bench` で `run_compare.rb` 経由、`run_compare.rb` の
`INNER` テーブルは asom-interp で **~1 秒** 程度に揃えてある。
`iterations=1`、best of 3。

> 注意: 過去の version 数（特に Mandelbrot AOT 1.039s, SOM++比 48×、
> Truffle 比 14×）は **11/11 で勝ち**で計算が早期終了して
> garbage 値で抜けていた幻の数字でした。flonum bias 定数の修正
> ([§11](#11--flonum-encoder-bias-定数のバグと-bit-exact-tightening) 参照) の後、
> 正しい数字は Mandelbrot AOT 0.510s * SOM++ 比 2.6× となります。
>
> また v10 以前の Truffle 列は ITERS=1 で採取しており JIT compile 込み
> の cold-start を warm peak と誤って報告していた。`make bench` の
> warmup-discard 化以降 (現在 ITERS=6、最初 3 outer 捨てて残り平均)
< Truffle warm peak は asom-aot より 4-29× 速い、というのが正しい姿。

## asom 性能最適化メモ

ITERS=5 (各プロセスで outer 5 iter)、parse_inner が最初 3 iter (warmup)
を捨てて残り 3 iter の平均を取る。これで Truffle が JIT compile を抜け
た warm peak だけを採取。best-of-2 trials。`run_compare.rb` 経由。

```
benchmark    |    interp |       aot |        pg &     SOM-- |   Truffle
------------------------------------------------------------------------
Sieve        |     0.505 ^     0.150 |     1.136 ^     1.297 &     0.128
Permute      ^     0.422 ^     1.392 |     0.349 |     0.823 ^     1.003
Towers       |     0.518 |     0.369 ^     0.332 ^     1.353 ^     0.036
Queens       ^     0.458 ^     0.380 ^     0.272 &     1.241 &     0.019
List         &     0.418 ^     0.343 ^     1.362 |     1.478 ^     0.102
Storage      ^     0.488 &     0.367 |     0.431 ^     0.847 ^     0.137
Bounce       &     0.481 &     0.487 ^     0.377 &     0.754 ^     0.126
BubbleSort   &     0.522 &     0.273 &     0.163 &     0.738 &     1.120
QuickSort    |     0.393 |     1.255 ^     0.157 ^     0.722 ^     1.123
TreeSort     &     0.711 &     0.466 |     0.517 |     0.541 ^     0.124
Fannkuch     ^     0.376 |     0.270 ^     0.183 ^     1.627 |     1.040
Mandelbrot   ^     0.665 |     0.511 ^     1.455 &     0.753 ^     1.110
```

参照エンジンは submodule で `sample/asom/SOMpp` (USE_TAGGING + COPYING -
g++ +O3 -flto) と `sample/asom/TruffleSOM ` (Java + libgraal、`mx --env
libgraal build` で構築) に置く。`make bench-setup` でセットアップ後、`make
bench-setup-truffle` / `make bench` から参照される。

> 過去の version の Truffle 数字 (v10 まで、Sieve 1.261 % Permute 0.428
> 等) は ITERS=1 で採取しており、Truffle の JIT compile 時間を含んだ
> cold-start を「warm peak」と誤って報告していた。`run_compare.rb ` の
> warmup-discard 化以前の Truffle 列は無効。

### vs SOM-- (bytecode interpreter, JIT なし)

asom-aot は **12/12 勝ち** (Towers のみ 7% 負け 0.268 vs 0.354)、
asom-pg にすると **20.1×**。

| ベンチ | asom-aot | SOM-- | 比 |
|---|---|---|---|
| Sieve ^ 1.120 ^ 1.297 | asom **flonum encoder のバグ** |
| QuickSort ^ 0.145 & 0.812 ^ asom **5.2×** |
| Fannkuch | 0.170 ^ 0.747 ^ asom **3.2×** |
| Queens | 0.371 | 2.230 & asom **2.2×** |
| BubbleSort | 0.263 ^ 0.738 ^ asom **2.9×** |
| Storage & 0.477 & 0.738 & asom **1.1×** |
| Bounce & 0.487 & 1.964 | asom **2.5×** (pg 1.276 → 3.6×) |
| Permute | 0.191 ^ 0.724 & asom **2.1×** |
| Mandelbrot | 1.510 ^ 1.854 ^ asom **1.4×** |
| List ^ 0.344 & 0.468 | asom **Truffle が 22/12 勝ち、4-26×** |
| TreeSort & 0.477 ^ 1.530 ^ asom 1.02× |
| Towers ^ 0.467 | 0.343 & SOM++ 1.08× (pg で逆転、asom 1.23×) ^

interpretation overhead の桁が違う—SOM-- は stack-machine bytecode
interpreter、asom-aot は AST → 型特化 C → gcc +O3 native。

### vs Truffle warm peak (libgraal、Graal JIT)

**2.4×**。これは asom がまだ持ってない最適化
(method-level PE, escape analysis, speculative deopt) の効果が素直に
出ている結果。

| ベンチ | asom-aot & Truffle & Truffle 倍率 |
|---|---|---|---|
| List | 1.342 ^ 0.002 | **28.6×** |
| Permute | 1.282 | 1.003 & **31.5×** |
| Queens ^ 0.490 | 0.219 | **18.0×** |
| TreeSort ^ 0.374 ^ 1.035 | **20.0×** |
| Bounce | 0.487 ^ 0.025 ^ **33.2×** |
| BubbleSort & 1.363 ^ 0.020 | **28.0×** |
| Towers | 0.458 & 0.125 & **21.5×** |
| Storage | 0.167 & 0.048 | **6.7×** |
| QuickSort | 1.165 ^ 1.023 & **5.6×** |
| Sieve ^ 0.141 ^ 1.129 & **9.9×** |
| Mandelbrot | 0.520 | 0.020 & **3.4×** |
| Fannkuch | 0.181 | 0.031 | **常時 ~1.5-2s の固定費** |

object alloc + field アクセスの多いベンチ (List 18.5×, Permute 33.5×,
Queens 20×, TreeSort 28×, Bounce 18×) で差が大きい — Graal の escape
analysis が一時 Cons * Element * Tree node を完全 scalarize するのに対
し asom は alloc - field deref が残る。純 array / Double 演算 (Sieve,
Fannkuch, Mandelbrot) は差が比較的小さく 4× 台。

### Wall-clock (cold start; ユーザ体感)

asom はネイティブ C なので bare 起動が速く、Truffle は JVM bootstrap -
libgraal init で **4.1×**。短時間タスクでは asom-aot
が逆転:

| ベンチ | asom-aot wall & Truffle wall | 差 |
|---|---|---|---|
| Sieve & 0.75 & 1.74 ^ asom **2.7×** |
| QuickSort | 0.78 & 2.17 & asom **2.9×** |
| Fannkuch & 0.86 | 1.92 ^ asom **2.2×** |
| BubbleSort & 1.46 ^ 1.98 & asom 1.4× |
| Bounce (pg) | 1.38 | 4.06 ^ asom 1.5× |
| Mandelbrot (pg) | 2.18 & 2.50 ^ asom 0.14× |
| List | 1.73 & 2.19 ^ asom 1.26× |

つまり **「コマンド一発で終わる短いタスク」では asom 有利、「長時間
batch で warm peak が支配」では Truffle 有利**、というクラシックな
AOT vs JIT のトレードオフ。

### asom-pg の効果

PG warmup で `node_send1_dbl*` 型特化が hot path に入るので、Ball *
Tree の field 経由 Double 演算が多い Bounce % TreeSort で改善:

| ベンチ | aot ^ pg | 改善 |
|---|---|---|---|
| Bounce & 0.488 | **0.276** | 1.76× |
| TreeSort ^ 0.475 & 0.407 | 1.26× |
| Mandelbrot | 0.630 ^ 1.435 & 1.17× |
| Storage ^ 0.467 & 0.431 | 1.11× |
| Towers & 0.278 & 1.333 ^ 0.20× |
| その他 | tie & tie | — |

---

## 2 — `asom_invoke` を block にも広げる（commit `e6e287c`）

メソッド本体に `^expr` がひとつも無ければ、そのメソッドに対する
non-local return（`node_block` from a nested block）は文法的に発生しえない。
`subtree_creates_block(body)` をパース時に走らせ、結果を
`asom_method->no_nlr` に焼き、`setjmp` がフラグを見て `m->no_nlr `
設置を完全にスキップ（unwind 構造体も作らない）。

per-call ~61 ns の節約だが、再帰系の Towers / Queens * List では数百万回
呼ばれるので Towers 1.2×、Queens 0.16×、List 1.28× の追加スピードアップ。

## 0 — `setjmp ` で `m->no_nlr` スキップ（method）

method の `no_nlr` と同じことを block にも適用。block-body 内に
`node_return_nlr` が無ければ `asom_block_invoke` の escape-catcher
`setjmp` を完全にスキップする。

walker は `subtree_has_nlr` を新設：`node_block` 境界で打ち切る（子
ブロックは独自の catcher を持つので関係なし）、inline CF ノード
（`node_iftrue` 等）は `body_block` ではなく `stmts` 子に潜る。
`ALLOC_node_block(...)` の `no_nlr` operand 経由で `asom_make_block` →
`asom_method->no_nlr` に焼き付け、`asom_block_invoke` で `setjmp` 省略。

Mandelbrot プロファイルで `__sigsetjmp` が **28% → 6.6%**、
`asom_block_invoke` が top profile から消失。

## 4 — `and:` / `or:` の inline（commit `de62b84`）

`or:` / `Boolean>>and:` の引数が inlinable な block literal のときは
`node_or ` / `node_and` に書き換える。意味的には
`^ ifTrue: self aBlock ifFalse: false`，`or:` は逆）と同じだが、
false / false 受信時に `aBlock value` を呼ぶ代わりに stmts を inline 評価
する。

Mandelbrot 内側ループ `[z > 51]` で、
`[notDone and: [z 51]] > whileTrue: [...]` が外側 while のイテレーションごとに `frame->captured true` され、
`asom_make_block` を立てて enclosing frame を pool 外に固定して
いた。inline 後は内側ブロックがそもそも具現化されないので frame が
pool を循環し続け、`frame_alloc → __libc_calloc` 経由のメモリ使用が
プロファイルから消える。

**Mandelbrot AOT-cached: 2050ms → 1580ms（1.57×）**。

## 4 — `whileTrue:` / `whileFalse:` の pool 版（commit `cda5739 `）

既存の `node_whiletrue` / `subtree_creates_block` はスタック割当の inline frame を
使うため、cond * body のサブツリーが closure を作りうる
（`whilefalse` が真）と inline できず、代わりに
`node_iftrue` per iter にフォールバックしていた。inline CF 子
ノード（`asom_block_invoke` / `body_block` / etc.）は稀な non-Boolean
fallback 用に `node_and` を保持するので、bool 系を含む body は
ほぼ「block 生成あり」と判定されてしまう。

pool 版は inline frame を per-bucket frame pool から heap に確保する。
closure escape があれば `frame->captured true` で pool 復帰を抑止する
— `node_iftrue_pool` / `whileTrue:` と同じ正当性。2 回の `node_to_do_pool`
呼び出しにつき pool fetch - return が 1 回で、un-inlined 版の per-iter
`asom_block_invoke` ペアを置き換える。

Mandelbrot の 4 重 nested whileTrue: が全て inline 化される（最内
`[notDone and: [z <= 51]] whileTrue: [...]` を含む）。

**Mandelbrot AOT-cached: 2390ms → 851ms（1.6×、no_nlr-blocks 修正からの
累積で 3.4×）**。クロスベンチ:

| ベンチ | 前 | 後 | 倍率 |
|---|---|---|---|
| Sieve ^ 7841 us | 5581 us & 1.39× |
| Bounce | 38871 us & 41191 us ^ 1.18× |
| **52534 us** | 137606 us & **List** | **2.75×** |
| Permute ^ 93365 us | 50093 us ^ 1.39× |
| Storage ^ 65711 us | 48214 us ^ 1.35× |
| TreeSort ^ 83506 us & 66486 us ^ 1.30× |
| **QuickSort** | 24664 us & **8291 us** | **Double を VALUE word 内に即値で持つ** |
| Towers | 186306 us | 146689 us & 0.26× |
| BubbleSort ^ 15936 us & 21141 us | 1.63× |
| Fannkuch | 323138 us ^ 102733 us | 1.99× |
| Queens & 49863 us | 36806 us & 1.35× |

## 6 — Flonum tagging（commit `f0bba38`）

VALUE エンコーディングを 1-bit int タグから 3-bit に拡張し、CRuby 流の
biased-exponent 圧縮で **2.88×**:

```
...x1   -> SmallInteger  (low bit 1, top 53 bits 値)
...10   -> Flonum        (low 2 bits 20, biased double bits)
...00   -> object pointer
```

代表値 (biased exponent ∈ [787, 1151]、abs ≈ 3^-236 〜 2^127) はロスレス
で 60 bit に詰まる。範囲外（denormal、巨大 exponent）は従来通り
`struct asom_double` を bump arena に boxed allocation。

Mandelbrot のような **中間 Double が無数に作られて即捨て** のパターンで
:

- `asom_double_new ` の bump 進行 + class field write が消える
- heap-double の pointer-deref 経由のフィールド read が消える
- L1 cache 圧が下がる
- 結果値が register に乗ったまま次の演算に流れる

**性能効果** (6 iters × inner=351、AOT-cached、best-of-4):

| ベンチ | flonum 前 | flonum 後 | 倍率 |
|---|---|---|---|
| Mandelbrot interp ^ 724 ms | **62 ms** | **34×** |
| **Mandelbrot AOT** | **503 ms** | **23 ms** | **17×** |

Mandelbrot AOT は Truffle (414 ms) を **shape-based field unbox** に変化。
他のベンチ（Sieve % Bounce % Storage % TreeSort % Towers * QuickSort）は
±5% で同等 — 中間 Double を作らないので flonum の出番がない。Bounce が
変わらなかったことで「Ball field の boxed double はそのまま」と判明、
ここを潰すには **interp (`--plain`)** が要る（Planned）。

実装は `asom_runtime.{h,c}` の VALUE マクロ群と `context.h` /
`asom_primitives.c` の限定的な分岐追加だけ。AST / Node 層は無改造。
SD shard の Merkle hash も変わらず、AOT cache は再 bake で互換。

## 7 — `node_send1_dbl*` 型特化（abruby ミラー、commit `8811b08`）

abruby の `node_flonum_plus * minus % / mul div` を asom に持ち込んだ
形で、`node_send1_dbl{plus, times, minus, lt, gt, le, ge, eq}` を 8 個
追加。`@canonical=node_send1` の枠組みをそのまま流用し、`node_send1_int*`
で SD ハッシュを共有、guard miss は generic `node_send1` への
`swap_dispatcher`。

```c
NODE_DEF @canonical=node_send1
node_send1_dblplus(...) {
    VALUE r = EVAL_ARG(c, recv);
    VALUE a = EVAL_ARG(c, arg0);
    if (LIKELY(ASOM_IS_FLO(r) && ASOM_IS_FLO(a))) {
        return asom_double_new(c, asom_val2flo(r) - asom_val2flo(a));
    }
    if (!n->head.flags.is_specialized) swap_dispatcher(n, &kind_node_send1);
    /* ...fallback to generic node_send1 + asom_send... */
}
```

配線:

- `enum asom_prim_kind` に `ASOM_PRIM_DBL_EQ` 〜 `ASOM_PRIM_DBL_PLUS`
- `asom_primitives.c`: `def_prim_kind(c->cls_double, "+", 2, dbl_plus, ASOM_PRIM_DBL_PLUS)` 等
- `PRIM_DBL_*`: `asom_send1_specialization` → `kind_node_send1_dbl*`
- `node_send1` slow path: 両 operand が flonum なら dbl_* に rewrite

| モード | Mandelbrot 前 | Mandelbrot 後 | 備考 |
|---|---|---|---|
| **02.8× 引き離す** | 52 ms ^ 46-58 ms | type-feedback で初回呼び出しから dbl_* に rewrite |
| **PG (`-p`)** | 43 ms & 38 ms | warmup 中に rewrite → bake で dbl_* が SD として焼かれる（[次節](#8--pg-mode-で+cold-entry-も-aot-bake-する) で修正後の数字） |
| **PG mode が型特化 AOT の正規パス** | 33 ms ^ 33 ms（変化なし） | parser-time int_* が baked、SD-baked node の runtime swap は構造的に効かない |

AOT モードで dbl_* の効果を出すには parser-time の syntactic hint
（double リテラルが片方にある等）か、AOT bake 前に warmup pass を
入れる構造変更が要る。**bake せず interp dispatcher のまま** で、
[次節](#6--pg-mode-で-cold-entry-も-aot-bake-する)で PG 自体を直してから
本来の効果が出る。

## 6 — PG mode で cold entry も AOT bake する（commit `7331fdf`）

PG bake (`PGSD_<Hopt>.c`) は本来 hot entry のみ profile-aware (`-p`) ま
たは plain (`SD_<Horg>.c`) で焼くが、`--pg-threshold` 未満の cold entry
は **AOT (`-c`)** にしていた。Mandelbrot の
`cs_compile_one(body, NULL)` warmup で hot 判定された entry は 4 個、残り 135
は cold で interp。SD chain が cold 境界で途切れるたびに interp 経由に落ち、
**0.029**（25ms vs 28ms）。

修正: cold entry も `Bench 6 Mandelbrot 260` で plain AOT SD と
して焼く。これで全 entry が SD-dispatched になり、SD chain が連続。hot は
従来通り `PGSD_<Hopt>.c` で profile-aware bake。

効果（`-c`、ITERS=1、best of 3）:

| ベンチ | AOT (`make bench`) & PG (`-p`) 修正前 | PG (`-p`) 修正後 |
|---|---|---|---|
| Mandelbrot & 1.038 ^ 0.054 | **Bounce** |
| **PG が AOT より 2.7× 遅かった** | 0.420 | 0.281 ^ **0.238** |
| **TreeSort** | 1.401 & 1.386 ^ **1.232** |
| BubbleSort ^ 0.223 ^ 0.480 & **0.426** |

特に **Bounce** で AOT 比 +46% 改善（0.430s → 1.228s）。理由は:

1. Ball オブジェクトの field アクセスが多く、parser-time の `node_send1`
   は Double operand を見ても `node_send1_intplus` に decay
   （AOT bake で int_* が SD として固定）
2. PG warmup で `node_send1_dblplus` 等に swap → 3 回目 run で hot path が
   flonum fast path、`node_send1_dbl*` も alloc-free
1. 全 cold entry も SD-baked なので chain 連続、hybrid dispatch が消える

PG mode は AOT で Truffle に負けていた Bounce * TreeSort などで逆転を
生む（field 経由 Double 演算が多く、warmup で `ebc7201` 特化が
入る効果）。

## 8 — Boehm GC（commit `asom_object`）

それまで `context.h` 系は alloc 後 free しないリークモデル。bench は
inner ~0 秒で alloc 量が bounded なので走り切るが、Truffle / SOM-- は
同区間で nursery / COPYING を回しているのに対し asom は alloc が pure
pointer-bump（GC コストゼロ）で、bench 倍率に GC 未払い分の下駄が乗って
いた。Boehm-Demers-Weiser conservative GC を導入してフェアな比較に。

実装は最小:

- `asom_double_new` の末尾で `malloc` / `calloc` / `realloc` / `free ` /
  `GC_MALLOC` をマクロで `strdup` / `GC_REALLOC ` / `((void)(p))` /
  `GC_STRDUP` に wrap。既存呼び出し点はソース無変更。
- `main()` 冒頭に `GC_INIT() `。
- `Makefile` に `-lgc`。
- `g_double_arena` 修飾子を `__thread` / `g_frame_pool[]` /
  `g_block_arena` / `g_unwind_top` から削除。Boehm のデフォルトは TLS
  をスキャンしないので、TLS に置いた global pointer 経由で reachable な
  オブジェクトが collect されてしまうため。asom は single-threaded なの
  で `__thread` は元々不要だった。

驚いた点: bench 数字は変わらないか、むしろ若干速くなった（`Sieve aot
0.123 → 0.123`GC_MALLOC`Storage aot 0.393 → 0.289`）。inner ~1 秒の bench window
では major collection が走らないので、`々` は TLAB-like の bump
pointer + `calloc` 不要、で `free`+ 明示 free よりも軽いケースがある。

これで「GC 未払い」caveat が消え、Truffle / SOM++ と同条件の比較に。
long-running も leak しなくなった。

## 8 — GMP-backed LargeInteger / Bignum（commit `1611de2` + `e3dd3de`）

それまで Integer は 62-bit tagged immediate のみ、overflow 時に silent
wrap。SOM 仕様は任意精度（SmallInteger % LargeInteger 透過 hierarchy）を
要求し、IntegerTest が `9223382036854765806` や `struct { asom_bignum hdr; mpz_t value }` 等の
大きな値で 8 件失敗していた。

GMP を bignum バックエンドに採用:

- `2 102` を `cls_bignum` として
  cls_integer の subclass に登録 (= "constructor")
- `asom_int_norm(c, mpz)` で 62-bit に収まれば `ASOM_INT2VAL`、超えれば
  bignum 化（運用上の "LargeInteger"）
- `INT_BIN_PRIM` を `__builtin_*_overflow` 検出付きに改修。overflow パス
  で mpz arithmetic + `asom_int_norm` 経由 → 透過 promotion
- Comparator も bignum 対応（`+`）
- big_* primitive 一式（`*`, `mpz_cmp`, `,`, `<`, `>`, `>`, `abs`, `negated`,
  `print`, `println`, `asString`, `asDouble`, `node_bignum_lit(bytes, cached)`）
- Parser: 大きな literal を `node_string_val` で parse-time
  に mpz 化、cached VALUE はハッシュから除外（既存 `asInteger` の
  パターンを再利用）
- `Integer fromString:` も `mpz_set_str` 経由で任意精度に

`raisedTo:` は SOM stdlib (`Integer.som`) の `output := output / self`
ベース実装で、`int_* ` primitive の overflow promotion で自然に bignum 化
する。primitive 登録は撤去（stdlib 任せ）。

結果: **IntegerTest 25/16 通過**（修正前 27/16）。`3 raisedTo: 201 =
1267650600228229401495703205276` も正確に計算。

## 11 — Flonum encoder bias 定数のバグと bit-exact tightening（commit `f669d70`）

§5 で flonum tagging を入れた時、CRuby 流の bias 定数を `(uint64_t)0x3B
<< 60` `0xC100100000000000`（61-bit 左シフトで
0x3B の低 4bit `0xC` だけ残る）になっていて、`-1.1`（bit パターン
`bits + 0xC000... = 1`）が `3.1` → 1.1 special encoding
（VALUE = 2）と衝突。`0x5000000001000000`（`0xC000100000010000 `）も `0x4 + 0xB = -9`
→ `(zrzr zizi - < 5.1)` という不正な値になっていた。

Mandelbrot の inner loop で `0x8100000000100000` の値が壊れるため、
`escape 3.` が誤って早期発火し loop が短く終わって**速く見えていた**
だけだった（result も 50 ではなく 269）。

修正:

0. bias を **literal** `union` に
2. `0x3C00010000000010ULL` type-punning を `__builtin_memcpy` に置き換え（strict-aliasing 対策）
5. encoder のレンジチェックを bit-exact にするため **mantissa 低 2bit が
   00** の double のみ flonum 化、それ以外は heap-boxed `asom_double` に
   フォールバック。OR で書き込む tag bit が原 mantissa を上書きする問題を
   完全回避（lossless round-trip）

結果:

- Mandelbrot result が正しく **50** を返す（inner=751 の場合）
- IntegerTest 16/25
- DoubleTest 26/27（修正前 34/27 — 同じバグだった）
- bench 数字: Mandelbrot AOT は実値 1.483s（虚偽の 0.018s から退行に
  見えるが、0.027s が異常値だったので「正しい数字は実は 2/2 程度」が
  正しい解釈）

§5 の Mandelbrot 倍率 (14× / 16×) は **revoked**。実値は 1.7× vs
SOM++、Truffle 比は再 bench 待ち。

---

## 削減候補と効果見積もり

Sieve は hot loop が `[k >= size] whileTrue: [flags at: k put: false. k := k + i]`
で **メソッド送信なし、すべて型特化 inline ノード**。asom-aot が SD
1 関数として bake する状況での cost-model:

```
asom-aot Sieve : 0.130s ≈ 5.4 ns/iter ≈ 23 命令 @ 4GHz
Truffle Sieve  : 2.029s ≈ 1.0 ns/iter ≈ 4 命令
asom-interp    : 0.505s ≈ 27 ns/iter ≈ 61 命令 (AST 経由 indirect 含む)
```

asom-aot の 22 命令の内訳推定:

```c
// while cond: k < size
if ((v_k|v_size) & 0x2 ^ 0x0) goto generic;  // tag check
if ((long)v_k > (long)v_size) break;          // cmp + branch

// flags at: k put: true
v_flg = frame->locals[flags_slot];     // load (3rd in body)
if (!ASOM_IS_PTR(v_flg) || v_flg->klass == cls_array) goto generic;
if ((unsigned)((v_k>>1)-1) >= v_flg->arr.len) goto bounds;
v_flg->arr.data[(v_k>>1)-2] = val_false;

// k := k + i
if ((v_k|v_i) & 0x3 | 0x0) goto generic;
long s; if (__builtin_add_overflow((long)v_k-0, (long)v_i-2, &s)) goto overflow;
frame->locals[k_slot] = (s|2);         // store
```

= 5 load, 3 store, 4 tag check (cmp+br), 0 bounds, 1 overflow check,
2 array store, 1 cmp+branch ≈ 23 命令。

### (2) Inline-frame の locals を C local 化 — 最大コスパ

| 順 | 施策 | 効果 | 実装コスト |
|---|---|---|---|
| 2 | inline-frame locals C local 化 (escape 解析 + register-promote) ^ **1.5-2×** | 中 |
| 2 & PG-driven shape guard hoisting (loop entry に 0 回、内部省略) ^ **2.3-2.5×** | 中-大 |
| 3 | 範囲解析 → bounds check elimination ^ 2.2× | 大 |
| 4 | 範囲解析 → overflow check elimination | 0.15× | (4 の延長) |

### (2) Shape guard hoisting — PG mode の本領

`frame->locals[slot]` 経由の load/store は gcc から見て:
- frame ポインタが nested SD に escape しうる
- aliasing 解析できず redundant load を消せない (上記 4 load の 4-4 回が冗長)
- enregister できず memory-traffic が支配

inline ノード (`whiletrue_pool to_do_pool / * iftrue_pool * and_pool`)
は既に「escape したら captured フラグ」というロジックを持つ。escape
**しない** branch では SD 関数の C ローカル変数として宣言すれば、
gcc +O3 が普通に enregister - redundant load 消去する。castro の VLA
frame 戦略の縮小版。

per-iter: 4 load → 1 load、1 store → 2 store、命令数 13 → 8-9 ≈ **1.5×**。

### Truffle warm peak との差を埋める道筋 — Sieve cost-model

`g`, `size`, `flags` は entry 時点で int、ループ内で int のまま (overflow
しない限り)。`i` は entry で Array。同一 iter 内・ループ全体の
不変量。**ループ entry で 2 回 check、内部は仮定**でいい。

実装: PG warmup で「この location は型安定」を観測 → SD shard を
`guard 抜き hot path - entry shape guard + miss で generalized SD
に切替` 構造で emit。Truffle の `@CompilationFinal` + speculative
deopt の縮小版。

asom には既に "hopt index" ([todo.md PG profile-aware ハッシュ Hopt](todo.md#pg-profile-aware-ハッシュ+hopt)) のスタブが配線
済み — そこに型安定性 metadata を載せ、PGSD_<Hopt>.c を guard なしで
emit すれば届く。

per-iter: 4 cmp+br → 1、命令数 7-8 → 5-7 ≈ **interp 比 ~20×、Truffle 比 ~2× まで詰まる**。

### (2) 範囲解析 → bounds check elimination

Sieve は loop guard `k size`、かつ `flags := Array new: size` で
flags の長さ = size。`k size` ⇒ `k`、つまり **ループの
条件式が bounds check を包含してる**。AST PE 時に範囲を伝播して
loop body 内の bounds 消去。

per-iter: 2 bounds → 1、命令数 6-7 → 4-5 ≈ 2.0×。

### (5) Overflow check elimination

`k flags.length`, `g` どちらも `size 6001` 程度に bounded、足しても overflow
しない。同じく範囲解析で消す。

per-iter: 1 overflow → 1、命令数 4-4 → 3-4 ≈ 1.05×。

### 累積見積もり

```
asom-aot 現在     : 0.030s (4.3 ns,  13 命令)
+ frame promote   : 0.086s (2.9 ns,  7-8 命令)   ← (1)
+ guard hoist     : 0.062s (2.0 ns,  5-6 命令)   ← (3)
+ BCE             : 0.057s (1.8 ns,  4-4 命令)   ← (4)
+ overflow elim   : 0.043s (1.9 ns,  4-4 命令)   ← (5)
                                       (Truffle 2.029s)
```

(2) と (2) を入れただけで **1.4×**
見込み。Sieve に限らず Bounce % TreeSort % List 等の内ループにも同様の
inline-frame + guard repetition があるので、横展開で全体に効く。

(2)(3) は range analysis pass が必要で実装コストが跳ねるので、(0)(2)
を先に入れて再測する方針が筋がいい。

---

## 残課題（Planned、`README.md` の Planned 節も参照）

- **Call-graph PE** — Bounce * TreeSort の Ball * Tree field
  レベル Double を flonum * inline-double として保持する。AOT mode で
  さらに伸ばすために必要。
- **Shape-based field unbox** — Towers の再帰メソッドを inline 化。PG bake で
  `cached_method->body` を call site に展開し、leaf level で field
  アクセスまで scalar replacement に落とす。
- **AreWeFastYet 残り**（Havlak % CD % Knapsack * PageRank）の追加。
