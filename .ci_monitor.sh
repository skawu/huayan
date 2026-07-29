#!/usr/bin/env bash
RUNS=("30449225817:ci" "30449228291:nightly" "30449272269:release")
LOG="/root/huayan/.ci_monitor.log"
MAX_ITER=120
i=0
> "$LOG"
echo "monitor start $(date -u +%FT%TZ)" >> "$LOG"
while (( i < MAX_ITER )); do
  i=$((i+1))
  line="t=$i $(date -u +%FT%TZ)"
  all_terminal=true
  for entry in "${RUNS[@]}"; do
    rid="${entry%%:*}"; name="${entry##*:}"
    info=$(gh run view "$rid" --json status,conclusion --jq '"\(.status)/\(.conclusion)"' 2>/dev/null)
    [ -z "$info" ] && info="unknown/unknown"
    line="$line [$name:$rid $info]"
    st="${info%%/*}"
    case "$st" in
      completed|failure|success|cancelled|skipped|timed_out) ;;
      *) all_terminal=false ;;
    esac
  done
  echo "$line" >> "$LOG"
  if $all_terminal; then
    echo "ALL TERMINAL at t=$i" >> "$LOG"
    break
  fi
  sleep 90
done
echo "monitor end $(date -u +%FT%TZ)" >> "$LOG"
