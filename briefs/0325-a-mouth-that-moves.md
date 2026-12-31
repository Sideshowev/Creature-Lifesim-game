# 0325: a mouth that opens

The new wembits smile and frown, but their mouth cannot open. They eat, talk and shout with it shut.

- `Content/Wembit/New`: both bodies get a cut along the lip line, the inside of a mouth with a tongue, and one more
  shape of the face, `mouth_open`, in which the chin goes down. Two small materials for each coat. New fur bindings,
  because the bodies changed. Skeletons, movements and all other materials stay.
- `SimWembitActor.h/.cpp`: the mouth opens between bites, for words, to pant, to cheer, to scold and to yawn after a
  sleep, a little when scared, and slightly when curious. Asleep it stays shut.

Done when: the mouth is seen open on both coats without gaps, it looks as before when shut, it opens in ordinary play,
and all tests and a full rebuild pass. No Windows user name or folder path is in the model files.
