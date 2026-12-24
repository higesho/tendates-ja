# 試験版を起動し、章 $1 の場面 $2 を開く
cd "$(dirname "$0")/.."
python tools/run.py start && timeout 30 python tools/run.py until 'Enter' texts >/dev/null
python tools/run.py cmd "press NewGame" >/dev/null
timeout 25 python tools/run.py until 'ApplyButton' buttons >/dev/null
python tools/run.py cmd "do WalesInteractive.Game.GameLogic LoadChapter $1" "do WalesInteractive.Game.GameLogic LoadScene $2"
