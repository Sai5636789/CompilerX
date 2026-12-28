#!/bin/bash
set -e
BIN=$1; DIR=$(dirname $0)/..
$BIN doctor > /tmp/cx_doctor.json 2>/tmp/cx_doctor.err
$BIN profile $DIR/examples/factorial.cx -O2 > /tmp/cx_profile.json
python3 - <<'PY'
import json
d=json.load(open('/tmp/cx_doctor.json'))
assert d['kernel'] and d['arch']
assert 'ebpf_usable' in d
if not d['ebpf_usable']: assert d['ebpf_blocker']
p=json.load(open('/tmp/cx_profile.json'))
assert p['schema']=='compilerx.profile/1'
assert 'NOT eBPF' in p['backend'], p['backend']
r=p['run']; assert r['exit_code']==0 and r['stdout'].strip()=='3628800', r
assert r['max_rss_kb']>0 and r['wall_ms']>=0
s=p['syscalls']
if s['source'].startswith('strace'):
    assert s['total_calls']>0
    names={x['name'] for x in s['by_name']}
    assert 'write' in names and 'execve' in names, names
    assert sum(x['calls'] for x in s['by_name'])==s['total_calls']
print('profile e2e passed; backend:',p['backend'],'syscalls:',s['total_calls'])
PY
