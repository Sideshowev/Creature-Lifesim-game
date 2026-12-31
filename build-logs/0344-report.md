# Report 0344: A fluffier edge

1. **Done:**
   - `SK_*_Shell`: about 3,200 tufts on the finest version and 1,000 on the next.
   - `M_NewWembit_Shell`: draws them along the outline.
   - A mistake of 0342 mended: the length of the fur is stored upside down on
     import, so the rules of 0342 for short fur (skin alone at the lips and
     nose, softer strokes on the face) did nothing. They work now.
2. **Not done:** a few tiny pale flecks are left on the russet cheek.
3. **Build:** full rebuild of the editor target passed (`build-logs/0344.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed. No material failed to compile.
   - 24 wembits at 1440p, Epic, RTX 5090, from 2, 4, 6 and 10 m: 5.6, 7.0, 6.5
     and 6.3 ms (0343: 5.6, 6.9, 6.6 and 6.4). Measured before the last two small
     changes to the tufts.
   - Filmed close up at 4K, and before those last changes in nine moments.
5. **Questions:** none.
