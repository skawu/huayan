#!/usr/bin/env bash
# Explicit opt-in, disposable GitHub-hosted Ubuntu VM only. Not normal CTest.
# No real secrets, no product credentials, no installation/publish operations.
set -Eeuo pipefail
umask 077
fail() { echo "DEV_END_TO_END=NOT VERIFIED: $*" >&2; exit 2; }
role_suffix=''; qualification_mode=full
if [[ $# == 4 && $1 == --preflight-only ]]; then
  preflight_only=1; qualification_mode=environment; repo=$(realpath "$2"); sha=$3; harness_sha=$4
elif [[ $# == 6 && ( $1 == --confirm-ephemeral-vm || $1 == --confirm-ephemeral-vm-delta ) ]]; then
  preflight_only=0; repo=$(realpath "$2"); sha=$3
  if [[ $1 == --confirm-ephemeral-vm-delta ]]; then
    role_suffix=-delta; qualification_mode=delta
  fi
  # Resolve build/tool paths only in the full mode, after the cheap preflight.
  exe_arg=$4; qt_arg=$5; harness_sha=$6
else
  fail 'usage: --preflight-only REPO EXACT_SHA HARNESS_SHA OR --confirm-ephemeral-vm[-delta] REPO EXACT_SHA QUALIFICATION_EXE QT_PREFIX HARNESS_SHA'
fi
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]] ||
  fail 'explicit GitHub-hosted disposable VM qualification only'
[[ $(. /etc/os-release; echo "$ID:$VERSION_ID") == ubuntu:24.04 ]] || fail 'Ubuntu 24.04 required'
[[ $sha =~ ^[a-f0-9]{40}$ && $(git -C "$repo" rev-parse HEAD) == "$sha" && ${GITHUB_SHA:-} == "$sha" ]] || fail 'candidate SHA mismatch'
git -C "$repo" diff --quiet HEAD -- || fail 'tracked checkout differs'
# The workflow commit must contain the exact already reviewed product source.
# The workflow/script cannot embed their own SHA, so bind the authenticated
# workflow SHA plus exact approved ancestor tree and a strict delta whitelist.
source_commit=ec699ea70412757921b9a3fa6b4f551a2961cffb
source_tree=b555689f3ae22eb95e3e2b2817f68343a7174ed5
[[ ${GITHUB_WORKFLOW_SHA:-} == "$sha" &&
   $(git -C "$repo" rev-parse "$source_commit^{tree}") == "$source_tree" ]] ||
  fail 'workflow/exact reviewed source tree mismatch'
[[ $harness_sha =~ ^[a-f0-9]{40}$ && $(git -C "$repo" rev-list --parents -n 1 "$sha") == "$sha $harness_sha" ]] ||
  fail 'workflow must be a separate single-parent commit over exact harness'
harness_tree=$(git -C "$repo" rev-parse "$harness_sha^{tree}")
git -C "$repo" merge-base --is-ancestor "$source_commit" "$harness_sha" || fail 'reviewed source is not actual harness ancestor'
[[ $(git -C "$repo" diff --no-renames --name-only "$harness_sha" "$sha") == .github/workflows/physical-qualification-once.yml ]] ||
  fail 'workflow commit must change only its own path'
allowed=(
 services/hy-service-engineering-asset/CMakeLists.txt
 services/hy-service-engineering-asset/tests/qualification/hyphysicalqualification.sh
 services/hy-service-engineering-asset/tests/unit/hyPhysicalFixture.h
 services/hy-service-engineering-asset/tests/unit/test_PhysicalPreflight.cpp
 services/hy-service-engineering-asset/tests/unit/test_PhysicalQualification.cpp
)
actual_delta=$(git -C "$repo" diff --no-renames --name-only "$source_commit" "$harness_sha" | LC_ALL=C sort)
expected_delta=$(printf '%s\n' "${allowed[@]}" | LC_ALL=C sort)
[[ $actual_delta == "$expected_delta" ]] || fail 'candidate changes beyond exact qualification whitelist'
printf 'reviewed_source=%s reviewed_tree=%s harness_sha=%s harness_tree=%s workflow_sha=%s workflow_tree=%s\n' \
  "$source_commit" "$source_tree" "$harness_sha" "$harness_tree" "$sha" "$(git -C "$repo" rev-parse "$sha^{tree}")"
printf 'QUALIFICATION_MODE=%s\n' "$qualification_mode"
[[ $(id -u) != 0 ]] || fail 'runner itself must be nonroot'
[[ -n ${RUNNER_TEMP:-} && -d $RUNNER_TEMP ]] || fail 'no runner scratch'
scratch=$(realpath -e "$RUNNER_TEMP") || fail 'runner scratch resolution failed'
[[ $(cat /proc/thread-self/uid_map | xargs) == '0 0 4294967295' &&
   $(cat /proc/thread-self/gid_map | xargs) == '0 0 4294967295' ]] || fail 'namespace not qualified'

mount_field() {
  local path=$1 field=$2 value
  # Default findmnt formatting pads MAJ:MIN. Explicit raw kernel output
  # avoids the real false negative without weakening the accepted syntax.
  value=$(LC_ALL=C findmnt --kernel --raw --noheadings --target "$path" --output "$field") ||
    fail "kernel findmnt query failed: $field"
  [[ -n $value && $value != *$'\n'* ]] ||
    fail "kernel findmnt field empty/multiple: $field"
  printf '%s' "$value"
}
block_node() {
  local node=$1 expected=$2
  [[ -b $node ]] || fail "actual block device node absent/not block: $node"
  python3 - "$node" "$expected" <<'PYBLOCK' ||
import os,stat,sys
st=os.stat(sys.argv[1])
actual=f"{os.major(st.st_rdev)}:{os.minor(st.st_rdev)}"
if not stat.S_ISBLK(st.st_mode) or actual!=sys.argv[2]:
    print(f"block node identity mismatch: actual={actual} expected={sys.argv[2]}",file=sys.stderr)
    raise SystemExit(2)
PYBLOCK
    fail "actual block node major/minor mismatch: $node"
}
qualify_mount() {
  local path=$1 phase=$2 fs block block_type parent disk_type disk_syspath sysfs_magic disk_mm
  fs=$(mount_field "$path" FSTYPE) || exit 2
  printf 'mount preflight phase=%s fstype=%q\n' "$phase" "$fs"
  [[ $fs == ext4 ]] || fail "non-ext4 kernel mount: $phase"
  majmin=$(mount_field "$path" MAJ:MIN) || exit 2
  printf 'mount preflight phase=%s raw_major_minor=%q\n' "$phase" "$majmin"
  [[ $majmin =~ ^[0-9]+:[0-9]+$ ]] || fail "malformed kernel major/minor: $phase"
  mountid=$(mount_field "$path" ID) || exit 2
  printf 'mount preflight phase=%s raw_mount_id=%q\n' "$phase" "$mountid"
  [[ $mountid =~ ^[1-9][0-9]*$ ]] || fail "malformed kernel mount ID: $phase"
  opts=$(mount_field "$path" OPTIONS) || exit 2
  printf 'mount preflight phase=%s options=%q\n' "$phase" "$opts"
  [[ $opts != *[[:space:]]* ]] || fail "malformed kernel options: $phase"
  sysfs_magic=$(stat -f -c %t /sys) || fail "actual sysfs unavailable: $phase"
  [[ $sysfs_magic == 62656572 ]] || fail "actual sysfs magic not qualified: $phase"
  [[ -e /sys/dev/block/$majmin ]] || fail "actual sysfs major/minor entry absent: $phase $majmin"
  dev=$(realpath -e "/sys/dev/block/$majmin") || fail "actual sysfs block identity unresolved: $phase"
  printf 'mount preflight phase=%s kernel_block=%q\n' "$phase" "$dev"
  [[ $dev == /sys/devices/* && $dev != */virtual/block/* ]] ||
    fail "virtual/unqualified kernel block ancestry: $phase"
  block=$(basename "$dev")
  [[ $block =~ ^[a-zA-Z0-9_-]+$ ]] || fail "invalid actual block name: $phase"
  [[ -r $dev/dev && $(cat "$dev/dev") == "$majmin" ]] ||
    fail "actual sysfs block major/minor mismatch: $phase"
  block_node "/dev/$block" "$majmin"
  block_type=$(LC_ALL=C lsblk --raw --noheadings --nodeps --output TYPE "/dev/$block") ||
    fail "actual lsblk type query failed: $phase"
  printf 'mount preflight phase=%s block_type=%q\n' "$phase" "$block_type"
  case "$block_type" in
    part)
      parent=$(LC_ALL=C lsblk --raw --noheadings --nodeps --output PKNAME "/dev/$block") ||
        fail "actual partition parent query failed: $phase"
      [[ $parent =~ ^[a-zA-Z0-9_-]+$ ]] || fail "actual partition parent missing/multiple/malformed: $phase"
      disk=$parent;;
    disk) disk=$block;;
    *) fail "not a direct kernel disk/partition: $phase";;
  esac
  [[ $disk != loop* && $disk != nbd* && $disk != rbd* && $disk != dm-* && $disk != zram* ]] ||
    fail "unqualified disk family: $phase"
  disk_type=$(LC_ALL=C lsblk --raw --noheadings --nodeps --output TYPE "/dev/$disk") ||
    fail "actual parent lsblk query failed: $phase"
  [[ $disk_type == disk ]] || fail "actual parent is not a kernel disk: $phase"
  [[ -e /sys/class/block/$disk/device && -r /sys/class/block/$disk/dev ]] ||
    fail "actual kernel disk device backing missing: $phase"
  disk_syspath=$(realpath -e "/sys/class/block/$disk") || fail "actual disk sysfs identity unresolved: $phase"
  [[ $disk_syspath == /sys/devices/* && $disk_syspath != */virtual/block/* &&
     ( $dev == "$disk_syspath" || $dev == "$disk_syspath/"* ) ]] ||
    fail "actual disk/partition ancestry mismatch: $phase"
  disk_mm=$(cat "/sys/class/block/$disk/dev")
  [[ $disk_mm =~ ^[0-9]+:[0-9]+$ ]] || fail "actual disk major/minor malformed: $phase"
  block_node "/dev/$disk" "$disk_mm"
  printf 'kernel disk-backed ext4 phase=%s mount_id=%s block=%s disk=%s disk_major_minor=%s\n' \
    "$phase" "$mountid" "$majmin" "$disk" "$disk_mm"
}
qualify_mount "$scratch" runner_temp_reference
reference_major_minor=$majmin; reference_device=$dev; reference_disk=$disk
# The actual runner home ancestors are not guaranteed traversable by the
# independent role users. Never change them. Only an existing, root-owned
# sticky /tmp on the exact same qualified block may be used.
[[ -d /tmp && ! -L /tmp && $(realpath -e /tmp) == /tmp &&
   $(stat -c '%u:%g:%a' /tmp) == 0:0:1777 ]] ||
  fail 'root-owned sticky /tmp unavailable; no fallback'
qualify_mount /tmp tmp_reference
[[ $majmin == "$reference_major_minor" && $dev == "$reference_device" && $disk == "$reference_disk" ]] ||
  fail '/tmp is not on the same qualified runner block; no fallback'
[[ ,$opts, != *,noexec,* ]] || fail 'actual /tmp mount has noexec'
initial_major_minor=$majmin; initial_mount_id=$mountid; initial_device=$dev; initial_disk=$disk
echo 'kernel disk-backed ext4; physical host storage and uninterruptible I/O deadline are not asserted'
sudo -n true || fail 'isolated VM setup unavailable'
base=$(sudo -n mktemp -d /tmp/huayan-physical-qualification.XXXXXXXX) || fail 'root scratch creation failed'
[[ $base =~ ^/tmp/huayan-physical-qualification\.[A-Za-z0-9]{8}$ &&
   -d $base && ! -L $base && $(sudo -n stat -c '%u:%g:%a' "$base") == 0:0:700 ]] ||
  fail 'unexpected root scratch identity'
suffix=$(basename "$base" | cut -d. -f2 | tr '[:upper:]' '[:lower:]')
origin="hyqo$suffix"; grant="hyqg$suffix"; reader="hyqr$suffix"
created=(); mounted=0; reader_job=''; ruid=''
cleanup_state() {
  local rc=0
  if [[ -n $reader_job ]]; then
    # This UID was freshly created by this harness; no pre-existing user is
    # ever targeted. Bound cleanup to its remaining test-only processes.
    sudo -n pkill -TERM -u "$ruid" 2>/dev/null || :
    sleep 1
    sudo -n pkill -KILL -u "$ruid" 2>/dev/null || :
    wait "$reader_job" 2>/dev/null || :
  fi
  if (( mounted )); then sudo -n umount -- "$base/fixture" || { echo 'qualification cleanup mount failed' >&2; rc=2; }; fi
  for u in "${created[@]}"; do
    sudo -n userdel -- "$u" || rc=2
    # Same-named group was not present before --user-group for this role.
    if ! getent passwd "$u" >/dev/null && getent group "$u" >/dev/null; then
      sudo -n groupdel -- "$u" || rc=2
    fi
    if getent passwd "$u" >/dev/null || getent group "$u" >/dev/null; then
      echo "qualification cleanup role remains: $u" >&2; rc=2
    fi
  done
  # Only the exact privately created scratch; never follow a remaining mount.
  if ! mountpoint -q "$base/fixture"; then
    sudo -n rm -rf --one-file-system -- "$base" || rc=2
  else
    rc=2
  fi
  [[ ! -e $base && ! -L $base ]] || rc=2
  return "$rc"
}
cleanup() {
  local rc=$?
  trap - EXIT
  set +e
  cleanup_state || rc=2
  exit "$rc"
}
trap cleanup EXIT
trap 'exit 2' HUP INT TERM
trap 'echo "DEV_END_TO_END=NOT VERIFIED (execution failed)" >&2' ERR
sudo -n chmod 0755 "$base"
work="$base/runner-staging"
sudo -n install -d -m 0700 -o "$(id -u)" -g "$(id -g)" "$work"
[[ $(stat -c '%u:%g:%a' "$base") == 0:0:755 &&
   $(stat -c '%u:%g:%a' "$work") == "$(id -u):$(id -g):700" ]] ||
  fail 'root scratch / private runner staging boundary unavailable'
sudo -n mkdir "$base/fixture"
sudo -n chmod 0755 "$base/fixture"
# A bind/remount is restricted to this newly created disposable scratch.
sudo -n mount --bind "$base/fixture" "$base/fixture"
mounted=1
sudo -n mount -o remount,bind,nodev,nosuid "$base/fixture"
fixture="$base/fixture"
qualify_mount "$fixture" bound
[[ ,$opts, == *,nodev,* && ,$opts, == *,nosuid,* && ,$opts, != *,noexec,* ]] || fail 'actual bound mount missing nodev/nosuid or has noexec'
[[ $majmin == "$initial_major_minor" && $dev == "$initial_device" && $disk == "$initial_disk" &&
   $mountid != "$initial_mount_id" ]] ||
  fail 'bound mount backing drifted or no distinct bind mount identity'
printf 'qualification kernel=%s candidate=%s runner_image=%s mount_id=%s fs=ext4 block=%s disk=%s options=%s\n' \
  "$(uname -r)" "$sha" "${ImageVersion:-unknown}" "$mountid" "$majmin" "$disk" "$opts"
echo 'kernel disk-backed ext4; physical host storage and uninterruptible I/O deadline are not asserted'
for u in "$origin" "$grant" "$reader"; do
  if getent passwd "$u" >/dev/null || getent group "$u" >/dev/null; then fail 'identity collision'; fi
  sudo -n useradd --system --user-group --no-create-home --shell /usr/sbin/nologin "$u"
  created+=("$u")
done
ouid=$(id -u "$origin"); guid=$(id -u "$grant"); ruid=$(id -u "$reader")
[[ $ouid != "$guid" && $ouid != "$ruid" && $guid != "$ruid" ]] || fail 'non-independent UID'
[[ $(id -g "$origin") != "$(id -g "$grant")" && $(id -g "$origin") != "$(id -g "$reader")" && $(id -g "$grant") != "$(id -g "$reader")" ]] || fail 'non-independent GID'
mountns=$(stat -Lc '%d:%i' /proc/thread-self/ns/mnt)
# Actual role process checks, not configuration assumptions. No privileged
# setters; identity and kernel evidence are collected in each requested role.
rolecheck() {
  local who=$1 expected_uid expected_gid
  expected_uid=$(id -u "$who"); expected_gid=$(id -g "$who")
  sudo -n -u "$who" env -i PATH=/usr/bin:/bin setpriv --no-new-privs bash -euc '
    [[ $(id -u) == "$1" && $(id -g) == "$2" && "$1" != 0 && "$2" != 0 ]]
    [[ $(id -G) == "$2" ]]
    [[ $(xargs </proc/thread-self/uid_map) == "0 0 4294967295" ]]
    [[ $(xargs </proc/thread-self/gid_map) == "0 0 4294967295" ]]
    [[ $(stat -Lc "%d:%i" /proc/thread-self/ns/mnt) == "$3" ]]
    awk -v u="$1" -v g="$2" '\''
      /^Uid:/ {a=($2==u&&$3==u&&$4==u&&$5==u)}
      /^Gid:/ {b=($2==g&&$3==g&&$4==g&&$5==g)}
      /^Cap(Inh|Prm|Eff|Amb):/ {c++; if($2!="0000000000000000") bad=1}
      /^NoNewPrivs:/ {n=($2==1)}
      END {exit !(a&&b&&c==4&&n&&!bad)}
    '\'' /proc/thread-self/status
    [[ $(LC_ALL=C findmnt --kernel --raw --noheadings --target "$4" --output ID) == "$5" ]]
    printf "role uid=%s gid=%s mountns=%s mount_id=%s cap_effective_permitted_inheritable_ambient=0 no_new_privs=1\n" "$1" "$2" "$3" "$5"
  ' -- "$expected_uid" "$expected_gid" "$mountns" "$fixture" "$mountid"
}
for u in "$origin" "$grant" "$reader"; do rolecheck "$u"; done
sudo -n install -d -m 0755 -o "$origin" -g "$origin" "$fixture/sources" "$fixture/origin"
sudo -n install -d -m 0755 -o "$grant" -g "$grant" "$fixture/grant"
sudo -n install -d -m 0700 -o "$reader" -g "$reader" "$fixture/reader"

# Genuine entry qualification before Qt/toolchain work. No shell-only
# simulation of executable access: copy and actually exec a trusted ELF.
true_source=/usr/bin/true
[[ -f $true_source && ! -L $true_source && $(stat -c %u "$true_source") == 0 ]] ||
  fail 'trusted ELF source is not an ordinary root-owned file'
true_mode=$(stat -c %a "$true_source")
[[ $true_mode =~ ^[0-7]{3,4}$ && $((8#$true_mode & 0022)) == 0 &&
   $(od -An -tx1 -N4 "$true_source" | tr -d '[:space:]') == 7f454c46 ]] ||
  fail 'trusted ELF source mode/header unqualified'
sudo -n install -m 0555 -o root -g root "$true_source" "$fixture/entry-probe-elf"
true_hash=$(sha256sum "$true_source" | cut -d' ' -f1)
[[ $(sha256sum "$fixture/entry-probe-elf" | cut -d' ' -f1) == "$true_hash" &&
   $(stat -c '%u:%g:%a:%h' "$fixture/entry-probe-elf") == 0:0:555:1 ]] ||
  fail 'trusted ELF copy mismatch'
printf 'trusted entry ELF sha256=%s\n' "$true_hash"
printf 'HUAYAN-ENTRY-PROBE/1\n' >"$work/entry-sentinel"
sudo -n install -m 0444 -o root -g root "$work/entry-sentinel" "$fixture/entry-sentinel"
namei -l "$fixture/entry-probe-elf"
namei -l "$fixture/entry-sentinel"
role_entry_probe() {
  local who=$1 part=$2
  rolecheck "$who"
  sudo -n -u "$who" env -i PATH=/usr/bin:/bin setpriv --no-new-privs \
      python3 - "$fixture" "$part" "$(id -u "$who")" "$(id -g "$who")" <<'PYENTRY' ||
import errno,os,stat,sys
path,role=sys.argv[1:3]
uid,gid=map(int,sys.argv[3:5])
if os.geteuid()!=uid or os.getegid()!=gid:
    raise RuntimeError("actual role identity mismatch")
fd=os.open("/",os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
try:
    for part in path.split("/"):
        if not part: continue
        nxt=os.open(part,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW,dir_fd=fd)
        os.close(fd); fd=nxt
        m=os.fstat(fd)
        print(f"role={role} actual directory {part} mode={stat.S_IMODE(m.st_mode):04o} uid={m.st_uid} gid={m.st_gid}")
    src=os.open("entry-sentinel",os.O_RDONLY|os.O_NOFOLLOW,dir_fd=fd)
    try:
        m=os.fstat(src)
        if not stat.S_ISREG(m.st_mode) or (m.st_uid,m.st_gid,stat.S_IMODE(m.st_mode),m.st_nlink)!=(0,0,0o444,1):
            raise RuntimeError("actual root-owned sentinel identity mismatch")
        if os.read(src,128)!=b"HUAYAN-ENTRY-PROBE/1\n":
            raise RuntimeError("actual sentinel byte mismatch")
    finally: os.close(src)
    try:
        # No truncate/create and never write even if unexpected access succeeds.
        unexpected=os.open("entry-sentinel",os.O_WRONLY|os.O_NOFOLLOW,dir_fd=fd)
    except OSError as exc:
        if exc.errno!=errno.EACCES: raise
        print(f"role={role} actual root source write EACCES")
    else:
        os.close(unexpected)
        raise RuntimeError("actual root source unexpectedly writable")
    own=os.open(role,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW,dir_fd=fd)
    try:
        m=os.fstat(own)
        wanted=0o700 if role=="reader" else 0o755
        if (m.st_uid,m.st_gid,stat.S_IMODE(m.st_mode))!=(uid,gid,wanted):
            raise RuntimeError("actual dedicated role directory identity mismatch")
        probe=os.open("entry-own-probe",os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW,0o600,dir_fd=own)
        try:
            data=b"HUAYAN-ROLE-OWN/1\n"
            if os.write(probe,data)!=len(data): raise RuntimeError("own probe short write")
            os.lseek(probe,0,os.SEEK_SET)
            if os.read(probe,128)!=data: raise RuntimeError("own probe readback mismatch")
        finally:
            os.close(probe)
            os.unlink("entry-own-probe",dir_fd=own)
        print(f"role={role} actual dedicated dir write/read/unlink PASS")
    finally: os.close(own)
finally: os.close(fd)
PYENTRY
    fail "actual role entry/permission probe failed: $part"
  sudo -n -u "$who" env -i PATH=/usr/bin:/bin setpriv --no-new-privs timeout --signal=TERM --kill-after=2s 10s "$fixture/entry-probe-elf" ||
    fail "actual ELF exec failed: $part"
  printf 'role=%s actual trusted ELF exec rc=0\n' "$part"
  sudo -n -u "$who" env -i PATH=/usr/bin:/bin setpriv --no-new-privs test ! -x "$work" ||
    fail "role can traverse private runner staging: $part"
}
role_entry_probe "$origin" origin
role_entry_probe "$grant" grant
role_entry_probe "$reader" reader
[[ $(sha256sum "$fixture/entry-sentinel" | cut -d' ' -f1) == "$(sha256sum "$work/entry-sentinel" | cut -d' ' -f1)" ]] ||
  fail 'entry probes changed immutable source sentinel'
if (( preflight_only )); then
  # Environment proof is not product qualification; all temporary OS state
  # must actually be removed before reporting this early-stage success.
  trap - EXIT
  cleanup_state || fail 'environment preflight cleanup failed'
  echo 'ENVIRONMENT_PREFLIGHT=PASS (no product qualification)'
  exit 0
fi
exe=$(realpath "$exe_arg"); qt=$(realpath "$qt_arg")
[[ -x $exe && -x $qt/libexec/rcc && -x $qt/bin/qmake ]] || fail 'prebuilt target and exact Qt tools required'
[[ $("$qt/bin/qmake" -query QT_VERSION) == 6.12.1 ]] || fail 'wrong Qt kit'
sudo -n install -m 0555 -o root -g root "$exe" "$fixture/qualification"
[[ $(sha256sum "$exe" | cut -d' ' -f1) == "$(sha256sum "$fixture/qualification" | cut -d' ' -f1)" ]] ||
  fail 'actual qualification executable copy mismatch'

role() {
  local who=$1 action=$2; shift 2
  sudo -n -u "$who" env -i PATH=/usr/bin:/bin \
    HUAYAN_PHYSICAL_QRC_EVIDENCE="$fixture/qrc-evidence.json" \
    HUAYAN_PHYSICAL_QRC_ARTIFACT="$fixture/resources.rcc" \
    HUAYAN_PHYSICAL_QUALIFICATION_REPO="$fixture/repo" \
    setpriv --no-new-privs bash -euc 'umask 022; exec timeout --signal=TERM --kill-after=5s 180s "$@"' -- \
    "$fixture/qualification" "$action" "$fixture" "$ouid" "$guid" "$ruid" "$@"
}
role "$reader" describe > "$work/receiver.identity"
[[ $(cat "$work/receiver.identity" | xargs) == "$ruid $(id -g "$reader") 1 $(id -g "$reader")" ]] || fail 'actual reader subject evidence mismatch'
sudo -n install -m 0444 -o root -g root "$work/receiver.identity" "$fixture/receiver.identity"
# Actual compiled resource bytes; do not infer RRC membership from source QRC.
# Inputs are tracked, pinned source bytes, and no source is executed.
qrc="$repo/resources.qrc"
registry=$(sha256sum "$qrc" | cut -d' ' -f1)
[[ $registry == f4ab29a66c1e17a2f494c362421e94297a49a11c1b892b4e525d1e9e25abb08a ]] || fail 'QRC registry drift'
"$qt/libexec/rcc" --binary --no-compress "$qrc" -o "$work/resources.rcc"
cat > "$work/readqrc.cpp" <<'CPP'
#include <QCoreApplication>
#include <QResource>
#include <QFile>
#include <QCryptographicHash>
#include <iostream>
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if(argc<3 || QString::fromLatin1(qVersion())!="6.12.1" || !QResource::registerResource(QString::fromLocal8Bit(argv[1]))) return 2;
    for(int i=2;i<argc;++i) {
        QString uri=QString::fromLatin1(argv[i]);
        if(!uri.startsWith("qrc:/")) return 2;
        QFile f(":"+uri.mid(4));
        if(!f.open(QIODevice::ReadOnly)) return 2;
        QByteArray bytes=f.readAll();
        if(bytes.isEmpty() || f.error()!=QFileDevice::NoError) return 2;
        std::cout<<argv[i]<<" "<<QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex().constData()<<"\n";
    }
}
CPP
g++ -std=c++20 -fPIC -I"$qt/include" -I"$qt/include/QtCore" "$work/readqrc.cpp" \
  -L"$qt/lib" -Wl,-rpath,"$qt/lib" -lQt6Core -o "$work/readqrc"
python3 - "$work" "$repo" "$sha" "$registry" <<'PY'
import hashlib, json, pathlib, subprocess, sys
base, repo = map(pathlib.Path,sys.argv[1:3])
entries = {
"qrc:/apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml": ("apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml","8318777c12476210db0d8fbf677dee9af40f9d4f345f0d44a4eec86a5a2ac584"),
"qrc:/apps/common/qml/components/equipment/HyIndustrialMotor.qml": ("apps/common/qml/components/equipment/HyIndustrialMotor.qml","909781aed0b3a30468183b2b2ae915927bcc282009ee41dc80dbaae275e842e3"),
"qrc:/apps/common/qml/components/equipment/HyPump.qml": ("apps/common/qml/components/equipment/HyPump.qml","2b7b008904e9972fa9d710d75f1bd7ed0e9ab37ad88fca52bb8d08467109a429"),
"qrc:/apps/runtime/qml/components/common/HyMetricCard.qml": ("apps/runtime/qml/components/common/HyMetricCard.qml","d1d83036622f653bbff57efe3b21cd6a2dc40eb5fb26acc84cfdf575a6a072c5"),
"qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml": ("apps/designer/qml/components/industrial/HyIndustrialMetricCardPreview.qml","023f9c8859350d506d122e2ff96d65e690bc8189a12a5b3f689d42e6acee51e4"),
"qrc:/huayan/designer/components/HyIndustrialPumpPreview.qml": ("apps/designer/qml/components/industrial/HyIndustrialPumpPreview.qml","76bfbec9619028d544dc34ca083bcff1908ba9b155f2e5cd46fdbfed53ebe95c")}
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
actual=dict(line.split() for line in subprocess.check_output([str(base/"readqrc"),str(base/"resources.rcc"),*entries],text=True).splitlines())
if set(actual)!=set(entries) or any(actual[u]!=h or digest(repo/p)!=h for u,(p,h) in entries.items()):
    raise SystemExit("real QResource/source mismatch")
ev=dict(sourceCommit="5087441273da615c2a657087dfc67f14a911724c",candidateCommit=sys.argv[3],sourceRegistryDigest=sys.argv[4],qtVersion="6.12.1",compiledArtifactDigest=digest(base/"resources.rcc"),resources=actual)
(base/"qrc-evidence.json").write_text(json.dumps(ev,sort_keys=True)+"\n")
print(json.dumps(ev,sort_keys=True))
PY
sudo -n install -m 0444 -o root -g root "$work/resources.rcc" "$fixture/resources.rcc"
sudo -n install -m 0444 -o root -g root "$work/qrc-evidence.json" "$fixture/qrc-evidence.json"
# The role processes receive only immutable necessary fixtures; they do not
# traverse the original checkout or receive Git credentials.
sudo -n install -d -m 0555 -o root -g root "$fixture/repo"
paths=(
  LICENSE resources.qrc
  schemas/assets/component.schema.json schemas/assets/kit.schema.json schemas/assets/template.schema.json
  assets/primitives/industrial-assets/components/component.industrial-pump.json
  assets/primitives/industrial-assets/components/component.industrial-metric-card.json
  assets/primitives/industrial-assets/components/component.industrial-belt-conveyor.json
  assets/primitives/industrial-assets/components/component.industrial-motor.json
  assets/primitives/industrial-assets/kits/kit.conveyor.monitoring-readonly.json
  assets/primitives/industrial-assets/kits/kit.pump-station-monitoring.json
  apps/common/qml/components/equipment/HyIndustrialBeltConveyor.qml
  apps/common/qml/components/equipment/HyIndustrialMotor.qml
  apps/common/qml/components/equipment/HyPump.qml
  apps/runtime/qml/components/common/HyMetricCard.qml
  apps/designer/qml/components/industrial/HyIndustrialMetricCardPreview.qml
  apps/designer/qml/components/industrial/HyIndustrialPumpPreview.qml
)
mkdir "$work/source-staging"
for path in "${paths[@]}"; do
  stage="$work/source-staging/$(basename "$path")"
  git -C "$repo" show "$sha:$path" > "$stage"
  cmp -s "$stage" "$repo/$path" || fail "source drift: $path"
  sudo -n install -d -m 0555 -o root -g root "$fixture/repo/$(dirname "$path")"
  sudo -n install -m 0444 -o root -g root "$stage" "$fixture/repo/$path"
  printf 'source_blob %s %s\n' "$(sha256sum "$stage" | cut -d' ' -f1)" "$path"
done
role "$origin" "prepare$role_suffix"
# Freeze only the freshly assembled test source before either signature.
sudo -n chown -hR root:root "$fixture/sources"
sudo -n find "$fixture/sources" -xdev \( -type d -o -type f \) -exec chmod a-w {} +
# The delta contains only the corrected missing-dependency fixture and two
# dynamic packages plus an unaffected conveyor control, not full static reruns.
# Static permission denial already passed on the prior genuine VM run.
denied="$fixture/sources/denied/components/component.industrial-pump.json"
if [[ $qualification_mode == delta ]]; then
  [[ ! -e "$fixture/sources/denied" && ! -L "$fixture/sources/denied" ]] ||
    fail 'delta unexpectedly contains full-only static denial fixture'
else
  [[ -f $denied && ! -L $denied ]] || fail 'real permission-denial fixture missing'
  sudo -n chmod 000 "$denied"
fi
for u in "$origin" "$grant" "$reader"; do
  sudo -n -u "$u" env -i PATH=/usr/bin:/bin setpriv --no-new-privs test ! -w "$fixture/sources" || fail 'asset source writable by qualification role'
  if [[ $qualification_mode != delta ]]; then
    sudo -n -u "$u" env -i PATH=/usr/bin:/bin setpriv --no-new-privs test ! -r "$denied" || fail 'OS permission denial not effective'
  fi
done
publish() {
  local who=$1 part=$2 expected_uid file mode
  expected_uid=$(id -u "$who")
  file="$fixture/$part/$part.bin"
  if pgrep -u "$expected_uid" >/dev/null; then fail "issuer processes remain: $part"; fi
  [[ -f $file && ! -L $file && $(stat -c '%u:%h' "$file") == "$expected_uid:1" ]] ||
    fail "issuer output is not a single owned regular file: $part"
  mode=$(stat -c '%a' "$file")
  [[ $mode =~ ^[0-7]{3,4}$ && $((8#$mode & 0022)) == 0 ]] || fail "issuer output mode unsafe: $part"
  [[ $(find "$fixture/$part" -mindepth 1 -maxdepth 1 -printf '%f\n') == "$part.bin" ]] ||
    fail "unexpected issuer artifact (never publish keys): $part"
  sudo -n chown root:root "$fixture/$part"; sudo -n chmod 0555 "$fixture/$part"
  # Root-owned staging and destination are on the same exact binding mount.
  sudo -n install -m 0444 -o root -g root "$file" "$fixture/.$part.bin.staged"
  sudo -n mv -fT "$fixture/.$part.bin.staged" "$file"
  printf '%s signed envelope SHA256 %s\n' "$part" "$(sha256sum "$file" | cut -d' ' -f1)"
}
role "$origin" "origin$role_suffix"
publish "$origin" origin
role "$grant" "grant$role_suffix"
publish "$grant" grant
source_digest() {
  # Independent assembler reads denied files without granting reader access.
  # Only the explicitly known dynamic paths may differ in normalized evidence.
  sudo -n python3 - "$fixture/sources" "$1" "${oldmode:-444}" <<'PYHASH'
import os,stat,hashlib,json,sys
root,mode=sys.argv[1:3]
original_perm=int(sys.argv[3],8)
result=[]
permission="dynamic-permission/components/component.industrial-pump.json"
root_a="dynamic-root"; root_b="dynamic-root-replacement"
def normalize(path):
    if mode!="active": return path
    prefix,sep,suffix=path.partition("/")
    if prefix==root_a: prefix=root_b
    elif prefix==root_b: prefix=root_a
    return prefix+sep+suffix
def walk(path):
    m=os.lstat(path)
    rel=normalize(os.path.relpath(path,root))
    perms=m.st_mode
    mt,ct=m.st_mtime_ns,m.st_ctime_ns
    # Directory rename changes inode ctime and common parent mtime/ctime;
    # only these three directories and the chmod target have exemptions.
    if mode!="strict" and rel in (".",root_a,root_b,permission):
        if rel==permission:
            ct=None
            if mode=="active":
                if stat.S_IMODE(perms)!=0: raise RuntimeError("chmod denial not active")
                perms=stat.S_IFMT(perms)|original_perm
        else:
            ct=None
            if rel==".": mt=None
    record=[rel,perms,m.st_uid,m.st_gid,m.st_dev,m.st_ino,m.st_nlink,m.st_size,mt,ct]
    if stat.S_ISREG(m.st_mode):
        fd=os.open(path,os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK)
        try:
            got=os.fstat(fd)
            if (got.st_dev,got.st_ino)!=(m.st_dev,m.st_ino): raise RuntimeError("unstable source inode")
            h=hashlib.sha256()
            while data:=os.read(fd,65536): h.update(data)
            record.append(h.hexdigest())
        finally: os.close(fd)
    elif stat.S_ISLNK(m.st_mode): record.append(os.readlink(path))
    elif not stat.S_ISDIR(m.st_mode): raise RuntimeError("unexpected special file")
    result.append(record)
    if stat.S_ISDIR(m.st_mode):
        for name in sorted(os.listdir(path)): walk(os.path.join(path,name))
walk(root)
result.sort(key=lambda item:item[0])
print(hashlib.sha256(json.dumps(result,ensure_ascii=True,separators=(",",":")).encode()).hexdigest())
PYHASH
}
exchange_roots() {
  # No fallback to multiple renames. Kernel must actually support the atomic
  # exchange of these two known fixture directories within one parent.
  sudo -n python3 - "$fixture/sources" <<'PYEXCHANGE'
import ctypes,os,stat,sys
path=sys.argv[1]
fd=os.open(path,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
libc=ctypes.CDLL(None,use_errno=True)
try:
    a,b=b"dynamic-root",b"dynamic-root-replacement"
    x,y=(os.stat(name,dir_fd=fd,follow_symlinks=False) for name in (a,b))
    if not all(stat.S_ISDIR(v.st_mode) and v.st_uid==0 and not v.st_mode&0o222 for v in (x,y)):
        raise RuntimeError("unqualified exchange directories")
    if x.st_dev!=y.st_dev or x.st_ino==y.st_ino:
        raise RuntimeError("exchange requires distinct real same-device inodes")
    rename=libc.renameat2
    rename.argtypes=[ctypes.c_int,ctypes.c_char_p,ctypes.c_int,ctypes.c_char_p,ctypes.c_uint]
    rename.restype=ctypes.c_int
    if rename(fd,a,fd,b,2): raise OSError(ctypes.get_errno(),"RENAME_EXCHANGE failed")
    u,v=(os.stat(name,dir_fd=fd,follow_symlinks=False) for name in (a,b))
    if (u.st_dev,u.st_ino)!=(y.st_dev,y.st_ino) or (v.st_dev,v.st_ino)!=(x.st_dev,x.st_ino):
        raise RuntimeError("actual exchanged identity mismatch")
    print(f"real RENAME_EXCHANGE {x.st_dev}:{x.st_ino} <-> {y.st_dev}:{y.st_ino}")
finally: os.close(fd)
PYEXCHANGE
}
phase_pass() {
  # Exactly one real record, with nonzero matching passed/total counts.
  awk -v phase="$1" '
    $1==phase {n++; if(NF!=2 || $2 !~ /^[0-9]+\/[0-9]+$/) bad=1;
      split($2,x,"/"); if(x[1]+0<=0 || x[1]+0!=x[2]+0) bad=1}
    END {exit !(n==1&&!bad)}
  ' "$work/reader.log"
}
for u in "$origin" "$grant" "$reader"; do rolecheck "$u"; done
permission="$fixture/sources/dynamic-permission/components/component.industrial-pump.json"
oldmode=$(stat -c %a "$permission")
[[ -f $permission && ! -L $permission && $(stat -c '%u:%h' "$permission") == 0:1 && $oldmode == 444 ]] ||
  fail 'dynamic permission fixture not root-owned read-only regular'
before=$(source_digest strict)
normalized_before=$(source_digest normalized)
echo "assembler static source before $before"
ready="$fixture/reader/dynamic-ready"; applied="$fixture/dynamic-applied"
# The reader directory is intentionally 0700, not traversable by the
# nonroot runner. Inspect only the fixed marker through the trusted root
# assembler; never change ownership/modes or treat sudo failure as absence.
marker_state() {
  sudo -n python3 - "$ready" "$ruid" <<'PYMARKER'
import os,stat,sys
path,uid=sys.argv[1],int(sys.argv[2])
if os.geteuid()!=0: raise SystemExit(2)
parent=os.lstat(os.path.dirname(path))
if not stat.S_ISDIR(parent.st_mode) or parent.st_uid!=uid or stat.S_IMODE(parent.st_mode)!=0o700:
    raise SystemExit(2)
try:
    marker=os.lstat(path)
except FileNotFoundError:
    raise SystemExit(3)
if (not stat.S_ISREG(marker.st_mode) or marker.st_uid!=uid or
    marker.st_nlink!=1 or stat.S_IMODE(marker.st_mode)!=0o444 or marker.st_size>96):
    raise SystemExit(2)
raise SystemExit(0 if marker.st_size==96 else 4)
PYMARKER
}
state=0
marker_state || state=$?
[[ $state == 3 && ! -e $applied && ! -L $applied ]] || fail 'unexpected existing/inaccessible dynamic marker'
role "$reader" "reader$role_suffix" >"$work/reader.log" 2>&1 &
reader_job=$!
# The genuine C++ reader writes this marker only after same-context static
# qualification. Never manufacture readiness or allow unbounded polling.
wait_started=$SECONDS
while :; do
  state=0
  marker_state || state=$?
  case $state in
    0) break ;;
    3|4) ;; # actual absent or validator-observed incomplete exclusive write
    *) fail 'dynamic readiness marker metadata/assembler access failure' ;;
  esac
  if ! kill -0 "$reader_job" 2>/dev/null; then cat "$work/reader.log"; fail 'reader exited before dynamic readiness'; fi
  (( SECONDS-wait_started < 120 )) || { cat "$work/reader.log"; fail 'dynamic readiness timeout'; }
  sleep 0.1
done
# Extract strictly bounded, exclusive reader-produced protocol marker, not
# arbitrary contents. Publish its exact bytes only after root mutation evidence.
sudo -n python3 - "$ready" "$ruid" >"$work/ready.validated" <<'PYREADY'
import os,stat,re,sys
p,uid=sys.argv[1],int(sys.argv[2])
fd=os.open(p,os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK)
try:
    s=os.fstat(fd)
    if not stat.S_ISREG(s.st_mode) or s.st_uid!=uid or s.st_nlink!=1 or stat.S_IMODE(s.st_mode)!=0o444 or s.st_size>128:
        raise RuntimeError("untrusted readiness marker metadata")
    data=os.read(fd,129)
    if not re.fullmatch(rb"HUAYAN-QUALIFICATION-DYNAMIC/1\n[a-f0-9]{64}\n",data):
        raise RuntimeError("untrusted readiness protocol")
    sys.stdout.buffer.write(data)
finally: os.close(fd)
PYREADY
phase_pass STATIC_QUALIFICATION_PASS || fail 'reader did not report complete static qualification'
static_after=$(source_digest strict)
echo "assembler static source after $static_after"
[[ $before == "$static_after" ]] || fail 'static qualification changed frozen source'
sudo -n chmod 000 "$permission"
[[ $(stat -c %a "$permission") == 0 ]] || fail 'actual dynamic chmod failed'
sudo -n -u "$reader" env -i PATH=/usr/bin:/bin setpriv --no-new-privs test ! -r "$permission" ||
  fail 'actual dynamic access denial failed'
exchange_roots
active_normalized=$(source_digest active)
[[ $normalized_before == "$active_normalized" ]] || fail 'unexpected source mutation during dynamic boundary'
active_before=$(source_digest strict)
echo "assembler active source before $active_before"
sudo -n install -m 0444 -o root -g root "$work/ready.validated" "$fixture/.dynamic-applied.staged"
sudo -n mv -nT "$fixture/.dynamic-applied.staged" "$applied"
[[ ! -e "$fixture/.dynamic-applied.staged" && -f $applied && ! -L $applied &&
   $(stat -c '%u:%a:%h' "$applied") == 0:444:1 ]] || fail 'root applied marker publication failed'
reader_rc=0
wait "$reader_job" || reader_rc=$?
reader_job=''
cat "$work/reader.log"
active_after=$(source_digest strict)
echo "assembler active source after $active_after"
[[ $active_before == "$active_after" ]] || fail 'dynamic qualification changed active frozen source'
exchange_roots
sudo -n chmod "$oldmode" "$permission"
[[ $(stat -c %a "$permission") == "$oldmode" ]] || fail 'restore mode failed'
after=$(source_digest normalized)
echo "assembler normalized restored source before=$normalized_before after=$after"
[[ $normalized_before == "$after" ]] || fail 'unexpected restored source differences'
[[ $reader_rc == 0 ]] || fail "reader qualification failed rc=$reader_rc"
phase_pass DYNAMIC_QUALIFICATION_PASS || fail 'reader did not report real dynamic qualification'
if [[ $qualification_mode == delta ]]; then
  phase_pass QUALIFICATION_DELTA=PASS || fail 'reader did not report real delta qualification'
else
  phase_pass QUALIFICATION_FIXTURE=PASS || fail 'reader did not report real qualification'
fi
# Only the executable may report the actual qualified result; shell never
# fabricates PASS. Cleanup owns only synthetic, ephemeral qualification state.
