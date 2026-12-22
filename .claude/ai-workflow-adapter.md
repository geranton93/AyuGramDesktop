# Claude Code AI Workflow Adapter

Apply this adapter only when a command explicitly loads it. The shared
`.agents/skills/` workflow remains authoritative for task selection, artifacts,
source changes, builds, testing, commits, resumability, and AI publication.
Read `.agents/shared/engineering.md` for portable policy. This adapter supplies
tool mechanics only; it cannot weaken authorization, account safety, evidence,
review coverage, or independence gates.

## Delegation

- Use Claude Code's `Agent` tool wherever the shared workflow says to spawn a
  subagent, worker, performer, planner, or leaf.
- Treat `fork_turns: "none"` as a fresh Agent invocation with a self-contained
  prompt containing exact repository, task, artifact, and input paths. Do not
  rely on the parent conversation being inherited.
- Tell every disposable phase leaf Agent not to delegate and never to commit.
  Publication-owning orchestrators — `process-inbox`, `perform-task`, split
  routing, discovered routing, and pending-task consolidation — follow the
  shared workflow's exact helper, commit, and publication contract instead.
  Preserve its single-writer and one-stateful-performer constraints.
- Classify each assignment with
  [phase effort](../.agents/shared/phase-effort.md). Where that policy selects
  `medium` or justified `high`, explicitly pass `model: "opus"` on the Agent
  call. The `high` choice requires the parent's concrete reason from the
  inspected scope that the phase contains nothing complex. For `xhigh`, omit
  `model` to inherit the parent model; this remains the default for non-routine
  work.
  Classify the whole assignment: a performer or planner does not become
  `medium` because part of its work is routine. Do not pass a reasoning field
  — the Agent tool has none, so actual effort remains inherited. The `opus`
  pin changes the model, not the reasoning effort.
- Run every phase leaf as a synchronous foreground Agent call. The call
  returning is the completion signal: validate the required files and
  repository state right there, treating the short reply as notification
  only. Do not use background Agent calls plus shell `sleep`/`until` polling
  loops for phase leaves. Codex native wait and runtime-status controls do
  not apply in Claude Code. Leaves owe final artifacts and a compact result,
  with no heartbeat files or periodic progress reports.
- A leaf's return value IS its report. Never tell a leaf to send its findings
  back through `SendMessage`, and never wait on one to do so. A leaf has no
  address for its parent: an agent *type* such as `general-purpose` is not a
  reachable name, so the call fails, and a leaf that treats that failure as
  fatal loses work the foreground return would have delivered for free.
- Never arm a watcher, `Monitor`, background wait, or artifact poll around a
  leaf, and never end the turn holding one. A performer's turn ends only at a
  real task boundary — approved, genuinely blocked, split-required, or a global
  hard stop. Ending it with a progress report instead is a stall: the scheduler
  receives that report, the performer receives nothing, and the phase is
  stranded until a human or the scheduler resumes it. If a leaf's artifact has
  not landed, relaunch that phase in the foreground and wait for it in-turn.
- Use parallel Agent calls for independent leaves in one step. For the initial
  source-diff review, launch the general reviewer and all five standard lenses
  independently without sharing findings; under a capacity limit queue all six.
  No general-first retirement pass may prune initial coverage. Continue the
  general reviewer for synthesis only after all reports exist. After fixes,
  use the canonical focused general plus invalidated-specialist re-review.
  Assessed-disjoint implementation workers own isolated source/output paths and
  unique reports; only the coordinator updates shared plan/status artifacts.
- A long Debug build may run as background Bash; the harness re-invokes the
  session when a background command exits, so do not poll its log with sleep
  loops either.
- Claude Code may stop a background command while the machine is critically
  low on memory and say to start it again only when asked. For a configure,
  build or test run, "Low memory is not a result" in `AGENTS.md` is that
  request: wait 2-5 minutes in a background command, since foreground
  `sleep` is blocked, then rerun it. It is never a hard stop or a `Block`.
- When a synchronous leaf call returns without its required artifact, apply
  the stalled-leaf rule below. If allowed, retry that disposable phase
  once in a fresh Agent with more specific instructions. When Claude
  exposes a resumable agent id and more work is needed from that same
  stateful worker, resume that id. Never create a duplicate performer or
  launch a nested `claude` process from Bash.
- A Claude account usage-limit failure (HTTP 429) is an exception to
  the resume rule above. `SendMessage` resumes a worker on its spawn
  model. Confirm from the failure result that the worker stopped. Check
  that no child or command it started, such as a build or Telegram test
  run, can still write task or checkout state. If the writers cannot be
  shown stopped, report a global hard stop. Once they have stopped, use
  the usual resume path if the reported reset has passed and the id is
  resumable. Otherwise the scheduler starts one replacement performer
  or the performer starts one replacement leaf. That one replacement
  performer, after the writer check, is the Claude Code exception to
  the shared pipeline's "Never fresh retry the performer within the
  same attempt"; every other stop keeps that rule. Omit `model` at every
  effort so the replacement inherits the parent's current model. It
  continues from the saved artifacts. Never resume the failed id after
  replacement. If the replacement hits a usage limit, report a global
  hard stop. At either hard stop, leave the task `in-progress` and
  retain its artifacts for the next invocation.

  Before reporting either stop, check the failed worker's writers as
  above. At the second stop, that worker is the replacement. If any
  writer may still run, write the `writers not shown stopped:` record
  that the stalled-leaf rule below describes, naming each one, and put
  its path and those writers in the stop report. That rule also covers
  a final report that arrives late. A performer writes the record to
  the failed leaf's phase result log. A scheduler whose performer failed
  writes it to `work/logs/phase-performer.result.md` in that task.
- Before relaunching a phase whose leaf stalled, follow the usage-limit rule
  above for a Claude account usage-limit failure. For other stalls, check
  whether the original leaf and any child or command that can still write
  task or checkout state have stopped. If so, use the usual bounded retry.

  When the writers cannot be shown stopped, relaunch at most once if all
  writes go to the phase's own `work/` artifacts, its phase rules allow
  the retry, and each retry output can stay at a distinct path through
  validation and use. Reconcile the attempts using only completed output.
  The shared retry rule for incomplete `context.md` or `plan.md` still
  requires stopped writers. In every other case, including a phase that
  writes source or other checkout state, report a recoverable hard stop
  and leave the task `in-progress` with its artifacts for the next
  invocation.

  Before reporting that stop, write the phase's
  `work/logs/phase-<phase-name>.result.md` with `STATUS: BLOCKED` and a
  `BLOCKER:` that begins `writers not shown stopped:`. Name there each
  writer that may still run. Name a leaf by its Claude session, its agent
  id and which prompt or `SendMessage` it was last sent, where shown. Name a
  command by its handle or command line, working directory and PID where
  known. Put that log path and those writers in the stop report too.

  A later invocation checks that log before it resumes the task, as the
  `continue` skill's "1. Resume active batch work" says. In Claude Code, a
  Claude leaf has ended once its final report to that last prompt or
  `SendMessage` has arrived, or once the Claude Code session that ran it is
  shown to have exited. A report or command request that answered an
  earlier prompt does not count. When that final report arrives as a task
  notification, it also shows that the leaf's own background commands
  ended, except any command it names as still running. Check every other
  named command by its completion notification or a read-only process
  check. For a Codex leaf, use the recovery check in
  [Codex CLI leaves](../.agents/shared/codex-cli-leaves.md). A turn end,
  elapsed time or a new session alone does not show that a writer ended.
  The session that receives that final report after the stop updates that
  log and resumes nothing. First it adds to `BLOCKER:` each command the
  report names as still running, even one the log did not name. Then it
  adds to `NOTES:` only the writers the report shows ended.

  Two attempts writing the same artifact can leave the verdict up to write
  order. Re-read a completed artifact carrying two conflicting passes
  before acting. Judge the verdict on its merits, regardless of block order.
- Verify any cross-task code claim on the current branch before asserting it in
  a worker's prompt. A task reading `approved` means its AI record is approved
  on canonical master; it does not mean its commit is on this source checkout's
  branch, because another checkout may have performed it on its own. Telling a
  performer that a defect is already fixed, or a symbol already present, when it
  is not, invites a design built on a fact that is false here — `source-lineage`
  covers declared `depends_on`, not the informal context a prompt carries.
  Prefer naming the claim and asking the worker to check it.
- If the first real leaf Agent is rejected before work begins because nested
  delegation is unavailable, use same-session checklists only for work that
  does not require independence. Same-session review is self-review, not an
  independent approval: preserve it as such and request a fresh reviewer or
  human for the gate. Do not treat tool presence as a successful delegation probe.
- Whenever an Agent is asked to run `process-inbox`, `perform-task`, split-task
  routing, discovered-task routing, or pending-task consolidation — the
  orchestrating roles — explicitly tell it to read this adapter completely before the
  applicable shared skill or reference. Do NOT tell leaf phase agents to read
  this adapter: their phase prompts are self-contained and already carry the
  leaf rules (no delegation, no commits, final-reply contract); an
  adapter read there is wasted context.

## Model self-reporting

`workspace.py finish` requires `--model` and records it in the task's
`state.yaml`. In Claude Code, report the Claude model actually running the
performer, lowercase, without a context-window or date suffix:
`claude-opus-5`, `claude-sonnet-5`, `claude-fable-5`, `claude-haiku-4-5`. A
model id such as `claude-opus-5[1m]` becomes `claude-opus-5`. Take the value
from the model you are running as, never from the task, the queue, or another
checkout's records.

## Text handling

Do not run a dedicated line-ending or BOM check, normalization, repair, phase,
artifact, rebuild, or summary in Claude Code. In particular:

- ignore the tracked-text line-ending validation item in `process-inbox`;
- skip perform-task Phase 7 entirely on every host;
- ignore the pipeline's Normalize step and every Phase 7 prompt, result, retry,
  completion check, and reporting requirement;
- do not rewrite a file solely to change LF, CRLF, mixed endings, or BOM state.

Let normal Claude editing preserve the checkout's existing text convention.
This exception removes only explicit line-ending work; it does not relax any
content validation, owned-path rule, build, review, test, or publication gate.

## Source lineage and branch routing

The shared skills' source-lineage policy applies unchanged. Keep its timing
boundaries in the Claude orchestrator rather than delegating the decision to a
leaf:

- The parent `continue` command runs the startup `source-lineage` scan before
  freezing the batch. On a mismatch, report the lineage JSON and use
  `AskUserQuestion` to pause for human direction. Do not start an Agent, switch
  branches, or perform or route a cherry-pick, rebase, merge, backport,
  forward-port, or branch-sync task at this boundary.
- Once the batch is frozen, the parent scheduler owns the shared skill's safe
  pre-Phase-1 branch switch. Use Bash only for the required cleanliness,
  recovery-ref, process, and `git worktree list --porcelain` checks and for
  `git switch` to an existing compatible local branch. Never ask a performer or
  leaf Agent to integrate history.
- When a synchronous performer returns the shared pre-Phase-1 lineage stop,
  switch safely in the parent and resume that Agent id when Claude exposes one.
  If it exposes no resumable id, start one replacement performer only after the
  returned worker and repository checks prove there are no phase artifacts,
  source refs, overlay, or writes. This is a clean setup retry, not a second
  concurrent performer. For a project task, bring the missing prerequisites in
  and resume it the same way.
- A lineage mismatch first established after Phase 1 stays inside the
  performer: it restores owned/disposable state and publishes the shared
  task-local `Block`. Once the foreground call returns, `continue` brings in
  commits that exist and retries the task once, or records the attempt and
  proceeds with non-dependent batch work; it does not ask the human merely
  because that one task blocked.

`process-inbox` and discovered-routing Agents must use the shared receipt-only
disposition for requests whose sole work is moving an existing commit between
branches. Their initial prompts already require this adapter and the applicable
shared skill, so do not restate or weaken that routing rule in a leaf prompt.

## UI-driver capability

The shared Computer Use reference describes Codex's driver. In Claude Code,
treat that particular driver as unavailable unless an equivalent UI-driver
tool is actually exposed in the current session. Preserve the same policy:
`auto` uses the planned overlay fallback only when it decides the same claim,
while `required` reports the
exact unverified interaction. Driver availability never permits skipping the
selected runtime, overlay, account-safety, evidence, or other safety checks.

## Concurrent routing lane

The shared skill's discovered-follow-up routing and pending-task consolidation
publish through the checkout's `routing/<tag>` worktree
(`workspace.py route-ensure`, `route-publish`, `consolidate-publish
--routing`), never the slot, so they run beside the active performer. In
Claude Code run these two workers as BACKGROUND Agent calls: a background
child's completion notification is delivered to the scheduler session, which
validates the landed publication and updates its batch records before acting
on it. The two workers share that one worktree, so keep only one of them in
flight at a time. On builds with synchronous `Agent` calls, keep performers
and all other leaves in the foreground. Never end the invocation while a
routing or consolidation is unlanded. After a crash, the next invocation
recovers the routing worktree as the shared skill's "Resolve the workspace"
says.

For a Claude usage-limit failure, follow the Delegation rule. For other
stops, resume the Claude phase leaf through a synchronous foreground
`Agent` call, or with `SendMessage` to its id where `Agent` calls run in
the background. Validate its artifacts after the call returns or after
its completion notification under Delegation. If resumption is
unavailable, follow the Delegation rule for relaunching a stalled phase.
Do not replace foreground waiting with artifact polling. Do not end
the performer turn with a progress-only reply while a child or command is
pending, except for the live-child notification wait under Delegation.
