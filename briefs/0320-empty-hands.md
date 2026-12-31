# 0320: an empty hand is a small closed paw

Walking, running and standing, the new bodies hold their hands open with the fingers spread. An empty hand should
have its fingers side by side and a little closed, and be a loose fist when it runs.

- `SimWembitAnim.cpp`: `RestFingers` turns the fingers next to each other and closes them, in every pose. A hand
  that holds something still closes around it as before. Only joints turn.

Done when: on all three bodies no empty hand is spread while it walks, runs, stands, waves or cheers, a held fruit
still lies in both hands, and all tests and a full rebuild pass.
