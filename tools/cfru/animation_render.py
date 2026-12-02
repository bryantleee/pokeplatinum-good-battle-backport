"""Compile normalized GBA move programs to Platinum's battle animation VM and SPL.

Program control transfers remain native relative branches. Each drawable GBA
OBJ has one emitter and retains the source frame order and keyframe durations.
The native extension handles battler-relative coordinates in singles and doubles.
"""
import ast
from collections import Counter, deque
from dataclasses import dataclass, replace
from functools import lru_cache
import json
import operator
from pathlib import Path
import re
import struct

from animation_import import parse_op
from animation_tasks import fade, render_controller, render_task


ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'res/cfru_data/animation_assets'
ROLES = {'ANIM_ATTACKER': 0, 'ANIM_TARGET': 1, 'ANIM_ATK_PARTNER': 2,
         'ANIM_DEF_PARTNER': 3, 'ANIM_ATTACKER_PARTNER': 2, 'ANIM_TARGET_PARTNER': 3}
COLORS = {'BLACK': 0, 'WHITE': 0x7fff, 'RED': 31, 'GREEN': 31 << 5,
          'BLUE': 31 << 10, 'YELLOW': 1023, 'PURPLE': 31775}
BUILTINS = dict(ROLES, TRUE=1, FALSE=0, SPLIT_PHYSICAL=0, SPLIT_SPECIAL=1)
BUILTINS.update({'RGB_' + key: value for key, value in COLORS.items()})
OPERATORS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
             ast.LShift: operator.lshift, ast.RShift: operator.rshift, ast.BitOr: operator.or_,
             ast.BitAnd: operator.and_, ast.BitXor: operator.xor, ast.Mod: operator.mod,
             ast.Div: operator.floordiv, ast.FloorDiv: operator.floordiv}
QUERY = {'AnimTask_IsTargetPlayerSide': 1, 'AnimTask_GetAttackerSide': 10, 'AnimTask_IsAttackerPlayerSide': 2,
         'AnimTask_IsContest': 4, 'AnimTask_IsTargetSameSide': 5, 'AnimTask_IsTargetPartner': 6,
         'AnimTask_GetTimeOfDay': 7, 'AnimTask_GetLycanrocForm': 8,
         'AnimTask_GetFieldTerrain': 9, 'AnimTask_GetShellSideArmSplit': 0}


def expression_reader(constants, unknown):
    @lru_cache(maxsize=None)
    def integer(text):
        try:
            return int(text, 0)
        except ValueError:
            pass
        def visit(n):
            if isinstance(n, ast.Constant) and isinstance(n.value, int):
                return n.value
            if isinstance(n, ast.Name):
                if n.id in BUILTINS:
                    return BUILTINS[n.id]
                if n.id in constants and constants[n.id] != n.id:
                    return integer(str(constants[n.id]))
                unknown.add(n.id)
                return 0
            if isinstance(n, ast.BinOp) and type(n.op) in OPERATORS:
                return OPERATORS[type(n.op)](visit(n.left), visit(n.right))
            if isinstance(n, ast.UnaryOp):
                return {ast.UAdd: operator.pos, ast.USub: operator.neg, ast.Invert: operator.invert}[type(n.op)](visit(n.operand))
            if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == 'RGB':
                r, g, b = map(visit, n.args)
                return (r & 31) | ((g & 31) << 5) | ((b & 31) << 10)
            raise ValueError(text)
        return visit(ast.parse(text, mode='eval').body)
    return integer


def limit(n, low, high):
    return min(high, max(low, n))


def xy(x, y):
    return (x & 0xffff) | ((y & 0xffff) << 16)


def pack_words(words):
    return struct.pack('<%dI' % len(words), *(v & 0xffffffff for v in words))


@dataclass(frozen=True)
class Cue:
    name: str
    role: int
    target: int
    start: tuple
    end: tuple
    life: int
    variant: int = 0
    trajectory: int = 0
    curve: tuple = (0, 0)
    cycles: int = 1
    loop: bool = False
    along: int = -1
    motion: bytes = b""


@dataclass(frozen=True)
class Burst:
    timed: tuple


def sprite_cue(name, callback, role, args, ticks):
    # A GBA template's use-site anchor determines initial OAM priority. Many
    # callbacks position the sprite independently using their argument struct.
    a = list(args) + [0] * 10
    base = Cue(name, role, role, (a[0], a[1]), (a[0], a[1]), limit(sum(ticks), 8, 90))
    cb = callback.lower()
    if callback in ('AnimHitSplatBasic', 'AnimFlashingHitSplat', 'AnimSpriteOnMonPos'):
        return replace(base, role=a[2] & 3, target=a[2] & 3), True
    if callback == 'SpriteCB_HorizontalSlice':
        distance = (-1 if a[4] else 1) * a[2]
        return replace(base, end=(a[0] + distance, a[1]), life=max(1, abs(distance) // max(1, abs(a[3])))), True
    if callback in ('AnimRockFragment', 'AnimFireSpread'):
        return replace(base, end=(a[0] + a[2], a[1] + a[3]), life=a[4], variant=a[5]), True
    if callback == 'AnimNeedleArmSpike':
        offset = (a[2], a[3])
        start, end = ((0, 0), offset) if a[1] else (offset, (0, 0))
        return replace(base, role=a[0] & 1, target=a[0] & 1, start=start, end=end, life=a[4]), True
    if callback in ('AnimSolarBeamBigOrb', 'AnimSolarBeamSmallOrb'):
        return replace(base, role=0, target=1, end=(0, 0), life=a[2] or 20, variant=a[3]), True
    if 'translateanimspritetotargetmonlocation' in cb:
        return replace(base, role=0, target=1, end=(a[2], a[3]), life=a[4] or 16), True
    if callback == 'AnimParticleInVortex':
        anchor = a[6] & 3
        return replace(base, role=anchor, target=anchor, end=(a[0], a[1] - 24), curve=(a[2], 5),
                       trajectory=2, cycles=2, life=a[3] or 32, loop=True), False
    if callback in ('AnimPowerAbsorptionOrb', 'AnimAbsorptionOrb'):
        return replace(base, role=1, target=0, end=(0, 0), life=a[2] or 25), False
    if callback == 'AnimFlyUpTarget':
        return replace(base, role=1, target=1, life=abs(a[2]) // max(1, abs(a[3])),
                       end=(a[0], a[1] - abs(a[2]))), True
    if any(k in cb for k in ('falling', 'raindrop', 'starfall', 'teardrop', 'hailstone')):
        return replace(base, start=(a[0], a[1] - 72), life=abs(a[2]) or 22), False
    if any(k in cb for k in ('orbit', 'vortex', 'circle', 'spiral', 'danceorb', 'zapcannonspark')):
        return replace(base, trajectory=2, curve=(limit(abs(a[2]) or 21, 4, 60), 9), loop=True, life=32), False
    if any(k in cb for k in ('geyser', 'plume', 'flyup', 'endureenergy', 'drifting', 'bubblepair', 'steameruption')):
        return replace(base, end=(a[0] + limit(a[3], -28, 28), a[1] - 32), life=26), False
    if any(k in cb for k in ('beam', 'projectile', 'totarget', 'arrow', 'flyball', 'cannon', 'waterpulsebubble', 'slowflyingmusic', 'missile', 'throw', 'shoot', 'projector')):
        return replace(base, role=0, target=1, end=(0, 0), life=26), False
    if any(k in cb for k in ('scatter', 'fragments', 'spread', 'flyingparticle', 'sweet scent', 'petal')):
        return replace(base, end=(a[0] + limit(a[2], -42, 42), a[1] + limit(a[3], -42, 42)),
                       trajectory=1, curve=(0, -10), life=22), False
    if 'spriteonmonforduration' in cb:
        return replace(base, life=a[2] or 18), False
    if any(k in cb for k in ('hit', 'splat', 'kick', 'punch', 'flash', 'slash', 'spark', 'explode')):
        return replace(base, life=max(10, base.life)), False
    return base, False


def spa_resource(width, height, texture, blend, tag):
    header = bytearray(88)
    struct.pack_into('<I', header, 0, 0xc800)  # follows emitter; draw using each particle's current texture
    struct.pack_into('<I', header, 16, 4096)
    struct.pack_into('<H', header, 34, 0x7fff)
    struct.pack_into('<Ih', header, 44, height * 72, min(32767, width * 4096 // height))
    struct.pack_into('<HH', header, 60, 1, 20)
    struct.pack_into('<I', header, 84, tag & 0xffff)
    struct.pack_into('<5B', header, 68, 255, 26 if blend else 31, 128, texture, 1)
    # A single randomized initial frame bypasses SPL's uniformly-spaced frame
    # updater. The cue supplies the exact variable durations to the draw callback.
    return bytes(header) + bytes([texture]) + bytes(7) + struct.pack('<I', 0x10101)


def build_bank(cues, textures, report, resolve_tag):
    uses = Counter((cue.name, cue.variant) for cue in cues)
    if not uses:
        return None, {}
    art = {key: textures.get(*key) for key in uses}
    tags = {key: resolve_tag(textures.templates[key[0]].get('palette_tag', '0')) for key in art}
    texids = {}
    # Preserve one source frame per drawable template before spending remaining
    # slots on additional keyframes. Large native banks get their own key list.
    for frame in range(max(len(record['frames']) for record in art.values())):
        for key, _ in uses.most_common():
            frames = art[key]['frames']
            if frame < len(frames) and len(texids) < 64:
                texids.setdefault((frames[frame], tags[key]), len(texids))
    resources, cue_resources = {}, {}
    for key, record in art.items():
        sequence = [(frame, tags[key]) for frame in record['frames']]
        if sequence[0] not in texids:
            report['omitted_texture_templates'].append(key[0])
            continue
        previous, end_time, keys = texids[sequence[0]], 0, []
        for frame, duration in zip(sequence, record['ticks']):
            end_time += max(1, duration)
            if frame not in texids:
                report['reduced_frame_templates'].append(key[0])
            texture = texids.get(frame, previous)
            if keys and previous == texture:
                keys.pop()
            keys.append(end_time << 8 | texture)
            previous = texture
        data = spa_resource(record['width'], record['height'], texids[sequence[0]], record['blend'], tags[key])
        index = resources.setdefault(data, len(resources))
        cue_resources[key] = (index, keys)
    res, tex = b''.join(resources), b''.join(frame for frame, _ in texids)
    report.update(textures=len(texids), resources=len(resources), texture_bytes=len(tex))
    hdr = struct.pack('<4s4sHH5I', b' APS', b'12_1', len(resources), len(texids), 0x55524643,
                      len(res), len(tex), len(res) + 32, min(64, len(cues)))
    return hdr + res + tex, cue_resources


@lru_cache(maxsize=8192)
def parsed(line):
    op, args = parse_op(line)
    return op, tuple(args)


@lru_cache(maxsize=1)
def palette_tags():
    return json.loads((ASSETS / 'palette_tags.json').read_text())


@lru_cache(maxsize=1)
def task_sprite_catalog():
    return json.loads((ASSETS / 'task_sprites.json').read_text())


def task_particles(name, args, move, textures, audit):
    """Translate sprites created inside a donor task's frame callback."""
    a = list(args) + [0] * 8
    role = a[0] & 3
    title = move.get('name', '').lower()
    timetable = []
    def put(tick, art, role, target, start, end, life, **props):
        if art not in textures.templates:
            audit['missing_templates'].append(art)
            return
        timetable.append((tick, Cue(art, role, target, start, end, limit(life, 1, 180), **props)))

    if name in ('AnimTask_CreateSmallSteelBeamOrbs', 'AnimTask_CreateSmallSolarBeamOrbs'):
        art = 'gSteelBeamSmallOrbSpriteTemplate' if 'Steel' in name else 'gSolarBeamSmallOrbSpriteTemplate'
        for i in range(15):
            put(i * 7, art, 0, 1, (15, 0), (0, 0), 80)
    elif name == 'AnimTask_ElectricChargingParticles':
        # sElectricChargingParticleCoordOffsets, battle_anim_electric.c.
        offsets = [(58,-60),(-56,-36),(8,-56),(-16,56),(58,-10),(-58,10),(48,-18),(-8,56),
                   (16,-56),(-58,-42),(58,30),(-48,40),(12,-48),(48,-12),(-56,18),(48,48)]
        art = 'gLightOfRuinGrayChargeTemplate' if title == 'steel beam' else 'gElectricChargingParticlesSpriteTemplate'
        for i in range(limit(a[1], 1, 64)):
            speed = min(6, i // max(1, a[3]))
            put(i * (a[2] + 1), art, role, role, offsets[i % 16], (0, 0), 40 - speed * 5)
    elif name in ('AnimTask_Rollout', 'AnimTask_TectonicRageRollout', 'AnimTask_RolloutPathExplosions'):
        explosion = name == 'AnimTask_RolloutPathExplosions'
        tier = 4 if explosion else 1
        travel = (48 - tier * 8) if name != 'AnimTask_Rollout' else 32
        interval = max(1, travel // 8 - 1)
        art = 'gRolloutExplosionSpriteTemplate' if explosion else 'gRolloutMudSpriteTemplate'
        for i, tick in enumerate(range(interval, travel + 1, interval)):
            direction = 1 if i % 2 == 0 else -1
            start_x = direction * 4
            put(39 + tick, art, 0, 1, (start_x, 24), (start_x + direction * 20 + tier * 3, 24),
                18, trajectory=1, curve=(0, -16 - tier * 2), along=tick * 255 // travel)
    elif name == 'AnimTask_MaxSteelspike':
        for i in range(16):
            put(i, 'gMaxSteelspikeSpriteTemplate', 0, 1, (0, 42), (0, 16), 18,
                along=(i + 1) * 255 // 16)
        for x in (-5, 5):
            put(26, 'gMaxSteelspikeCurvedSpriteTemplate', 1, 1, (x, 35), (x, 0), 50)
    elif name in ('AnimTask_CreateIons', 'AnimTask_CreateRaindrops'):
        art = 'gIonSpriteTemplate' if name.endswith('Ions') else 'gRainDropSpriteTemplate'
        # The donor uses Random2 for spawn positions, independent of battle RNG.
        for i, tick in enumerate(range(0, min(a[2], 240), max(1, a[1]))):
            x, y = (i * 83 + 17) % 192 - 96, (i * 47 + 11) % 72 - 62
            put(tick, art, 0, 1, (x, y), (x + 14, y + 38), 17, along=124)
    elif name == 'AnimTask_VoltTackleBolt':
        art = 'gFairyLockChainsSpriteTemplate' if title == 'fairy lock' else 'gVoltTackleBoltSpriteTemplate'
        for i in range(14):
            x = -102 + i * 16
            put(i, art, 0, 1, (x, 10), (x, 10), 16, along=128)
    elif name == 'AnimTask_DrillPeckHitSplats':
        import math
        for i in range(8):
            x = round(16 * math.sin(i * math.pi / 4))
            y = round(16 * math.cos(i * math.pi / 4))
            put(i * 4, 'gFlashingHitSplatSpriteTemplate', 1, 1, (x, y), (x, y), 12)
    elif name == 'AnimTask_CreateBestowItem':
        put(0, 'ANIM_TAG_ITEM_BAG', 0, 1, (a[0], a[1]), (a[2], a[3]), a[4],
            trajectory=1, curve=(0, a[5]))
        audit['native_task_approximations'].append('Bestow uses the donor item-bag graphic')
    elif name in task_sprite_catalog():
        candidates = task_sprite_catalog()[name]
        art = next((n for n in candidates if n in textures.templates), None)
        if not art:
            return None
        role = 0 if name.endswith('Attacker') else 1
        if any(k in name for k in ('Bolt', 'Lightning', 'Flames', 'Hail', 'EyeDots')):
            for i in range(6):
                x, y = (i * 43) % 57 - 28, (i * 31) % 49 - 24
                put(i * 3, art, role, role, (x, y - 16), (x, y), 18)
        else:
            put(0, art, role, role, (0, 0), (0, 0), 32)
        audit['native_task_approximations'].append(name)
    else:
        return None
    return Burst(tuple(timetable))


def compile_animation(move, programs, textures, particle_id, bg_ids=None, sound_ids=None):
    """Return a Platinum animation script, optional SPL bank, and JSON-safe audit."""
    bg_ids = bg_ids or {}
    sound_ids = sound_ids or {}
    audit = {k: [] for k in ('partial_callbacks', 'native_task_approximations', 'unhandled_tasks',
                             'unhandled_ops', 'unknown_expressions', 'unresolved_sounds',
                             'missing_backgrounds', 'missing_templates', 'omitted_texture_templates',
                             'reduced_frame_templates', 'skipped_control_queries')}
    expressions = set()
    source_readers = {s: expression_reader({**palette_tags()[s], **c}, expressions)
                      for s, c in programs.get('source_constants', {}).items()}
    val = expression_reader(programs['constants'], expressions)
    counters = Counter()
    blocks = programs['blocks']
    events, states, pending, enqueued = [], {}, deque(), set()
    initial_regs = ((0, 0),) + ((-1, 0),) * 7 + ((-1, 0),)
    end = 'cleanup'
    def push(label, i, stack, registers):
        state = (label, i, stack, registers)
        if state not in enqueued:
            enqueued.add(state)
            pending.append(state)
        return state

    def emit(*words):
        events.append(words)

    def mark():
        return f'point_{len(events)}'

    def jump(state):
        emit(15, state)

    def callfunc(fn, *params):
        emit(45, fn, len(params), *params)

    def sprite(name, role, args):
        if render_controller(name, role, args, emit, callfunc, palette, audit):
            return
        art = textures.templates.get(name)
        if not art:
            # These source sprites operate on a battler/palette without drawing an OBJ.
            a = list(args) + [0] * 7
            battler = a[0] & 3
            target = 1 << (battler + 1)
            if 'SlideMonToOriginalPos' in name:
                callfunc(62, 2 if battler == 0 else 8)
            elif 'SlideMonToOffset' in name:
                callfunc(57, limit(a[4], 1, 90), limit(a[1], -96, 96), limit(a[2], -80, 80), target | 256)
            elif 'HorizontalLunge' in name or 'VerticalDip' in name or 'BowMon' in name:
                x, y = (0, a[0] or 6) if 'Horizontal' not in name else (a[0], 0)
                callfunc(36, x, y, limit(abs(a[1]), 1, 8), 1, (1 << (role + 1)) | 256)
            elif 'PaletteBlend' in name:
                palette(a[0], a[1], a[2], a[3], a[4])
            elif 'ShakeMonOrPlatform' in name:
                callfunc(68, limit(abs(a[0]), 1, 8), 0, limit(abs(a[1]), 1, 8), limit(a[2], 1, 30), 1, 0)
            else:
                audit['missing_templates'].append(name)
            return
        seq = art['animations'][0]
        cue, exact = sprite_cue(name, art['callback'], role, args, [t for _, t in seq])
        variant = cue.variant if 0 <= cue.variant < len(art['animations']) else 0
        cue = replace(cue, life=limit(cue.life, 1, 120), variant=variant,
                      start=tuple(limit(v, -120, 120) for v in cue.start),
                      end=tuple(limit(v, -120, 120) for v in cue.end))
        track = textures.motion(name, role, args) if role < 2 else None
        if track:
            data, life, source_variant = track
            if source_variant < len(art["animations"]):
                cue = replace(cue, motion=data, life=life, variant=source_variant)
                counters["sampled_sprite_cues"] += 1
                exact = True
        events.append(cue)
        if not exact:
            audit['partial_callbacks'].append(art['callback'])
        counters['sprite_cues'] += 1

    def palette(mask, step, start, finish, color):
        fade(emit, mask, step, start, finish, color)

    def clone(role, dx, dy, ticks, strength, color):
        # Native Platinum reconstructs the actual battler's 80×80 char/palette,
        # including shininess, form, substitute and current facing.
        emit(56, 57, 0, 58, role, 0, 0, 0)
        emit(92, 2, xy(0, 0), xy(dx, dy), ticks, strength << 16 | color)
        emit(1, 60, 0, 59)

    def task(name, args):
        if name in ('AnimTask_CreateSpotlight', 'AnimTask_RemoveSpotlight'):
            emit(92, 3, int('Create' in name), 0, 0, 0)
            return
        if name == 'AnimTask_HardwarePaletteFade' and move.get('name') in ('Spotlight', 'Oceanic Operetta'):
            # Bits 6/7 of GBA BLDCNT select brightness increase or decrease.
            mode, delay, start, end, _ = args
            sign = -1 if mode & 0xc0 == 0xc0 else 1
            emit(92, 4, sign * start, sign * end, max(1, abs(start - end) * (delay + 1)), mode & 0x3f)
            return
        if name == 'AnimTask_DoomDesireLightBeam':
            change_bg(('BG_DOOM_DESIRE_BEAM',))
            emit(92, 5, 0, 0, 126, 0)
            return
        if name == 'AnimTask_SetPsychicBackground':
            emit(92, 0, 1, 0, 0, 0)
            return
        if name == 'AnimTask_LoadSandstormBackground':
            change_bg(('BG_SANDSTORM',))
            emit(91, 6, -1536, -256, 1, -1)
            counters['restore_task_bg'] += 1
            return
        if name in ('AnimTask_AlphaFadeIn', 'AnimTask_ConversionAlphaBlend', 'AnimTask_FadeOutParticles'):
            if name == 'AnimTask_AlphaFadeIn':
                start, end = limit(args[0], 0, 16), limit(args[2], 0, 16)
                ticks = abs(start - end) * (max(0, args[4]) + 1) * 2
            else:
                start, end = 16, 0
                ticks = 64 if 'Conversion' in name else 32
            emit(92, 1, start * 31 // 16, end * 31 // 16, max(1, ticks), 0)
            return
        if name == 'AnimTask_MoonlightEndFade':
            emit(92, 1, 24, 0, 32, 0)
            palette(0x1f, 1, 8, 0, 0x7fff)
            audit['native_task_approximations'].append(name)
            return
        if name in ('AnimTask_NightShadeClone','AnimTask_NightmareClone', 'AnimTask_SpiteTargetShadow',
                    'AnimTask_MoveTargetMementoShadow','AnimTask_TraceMonBlended','AnimTask_AttackerPunchWithTrace',
                    'AnimTask_SnatchOpposingMonMove'):
            role = 0 if name in ('AnimTask_TraceMonBlended','AnimTask_AttackerPunchWithTrace') else 1
            dx = -36 if name == 'AnimTask_SnatchOpposingMonMove' else 16
            clone(role, dx, -10, 18, 10 if role else 6, 0x4008 if role else 0x7fff)
            audit['native_task_approximations'].append(name)
            return
        if name == 'AnimTask_CreateSurfWave':
            effect = 'SLUDGE_WAVE' if args and args[0] == 2 else 'SURF'
            player, foe = f'BG_{effect}_PLAYER', f'BG_{effect}_OPPONENT'
            change_bg((player, foe, player))
            emit(91, 6, 384, -256, 1, -1)
            emit(0, 64)
            emit(91, 7, -1)
            emit(18, 0, 1, 20)
            audit['native_task_approximations'].append('Surf scanline shape')
            return
        if name in ('AnimTask_TerrainPulse', 'AnimTask_TechnoBlast'):
            # The battle controller already wrote the live type to the animation packet.
            return
        if render_task(name, args, emit, callfunc, palette, audit):
            return
        burst = task_particles(name, args, move, textures, audit)
        if burst:
            if name in ('AnimTask_Rollout', 'AnimTask_TectonicRageRollout'):
                import animation_tasks as motion
                motion.track(emit, motion.POSITION, 0, [(10, -34, 12), (20, -34, 12), (10, 0, 0)],
                             flags=motion.MIRROR_X | motion.RELATIVE | motion.RESTORE_END)
            events.append(burst)
            counters['task_sprite_cues'] += len(burst.timed)
            return
        a = list(args) + [0] * 10
        role = a[0] & 3
        mask = (1 << (role + 1)) | 256
        if name == 'SoundTask_WaitForCry':
            emit(89, 1, 0)
        elif name in ('SoundTask_PlayDoubleCry', 'SoundTask_PlayCryWithEcho', 'SoundTask_PlayCryHighPitch'):
            emit(89, 3 if name.endswith('HighPitch') else 4, role)
        elif name in ('AnimTask_ShakeMon', 'AnimTask_ShakeMon2', 'AnimTask_ShakeMonInPlace'):
            callfunc(36, limit(abs(a[1]), 0, 24), limit(abs(a[2]), 0, 24),
                     limit(a[4] + 1, 1, 12), limit(a[3] // 2, 1, 40), mask)
        elif name == 'AnimTask_HorizontalShake':
            callfunc(36, limit(abs(a[1]), 1, 12), 0, 1, limit(a[2] // 2, 1, 32), mask)
        elif any(k in name for k in ('ShakeTarget', 'ShakeBattlePlatforms', 'ShakeScreen')):
            callfunc(36, 3, 2, 1, 8, 264)
        elif name in ('AnimTask_BlendBattleAnimPal', 'AnimTask_BlendBattleAnimPalExclude'):
            palette(a[0], a[1], a[2], a[3], a[4])
        elif name in ('AnimTask_BlendColorCycle', 'AnimTask_BlendMonInAndOut'):
            palette(a[0], a[1], a[3], a[4] or 8, a[5])
            audit['native_task_approximations'].append(name)
        elif name in ('AnimTask_InvertScreenColor', 'AnimTask_HardwarePaletteFade', 'AnimTask_MetallicShine'):
            callfunc(34, 2 if 'Metallic' in name else 10, 1, 0, 0x7fff, 10, 2)
            audit['native_task_approximations'].append(name)
        elif name == 'AnimTask_ScaleMonAndRestore':
            mask = 256 | (1 << ((a[3] & 3) + 1))
            callfunc(42, mask, 256, limit(256 - a[0] * a[2], 128, 390), 256,
                     limit(256 - a[1] * a[2], 128, 390), 256, 1, limit(a[2], 2, 50))
        elif any(k in name for k in ('Growth', 'Squish', 'Stretch', 'RockMon', 'Flail', 'SwayMon', 'Splash',
                                     'RotateMon', 'TeeterDanceMovement', 'TranslateMonElliptical', 'WindUpLunge')):
            callfunc(36, limit(abs(a[1]), 2, 8), limit(abs(a[2]), 2, 7), 2, 3, mask)
            audit['native_task_approximations'].append(name)
        elif 'AllBattlersVisible' in name or 'AllBanksVisible' in name:
            for i in (2, 3):
                # Do not touch a singles participant when the role has no partner.
                emit('double-visible', i, 1)
        elif 'AllBattlersInvisibleExcept' in name or 'AllBanksInvisibleExcept' in name:
            for i in (2, 3):
                emit('double-visible', i, 0)
        elif name == 'AnimTask_StartSlidingBg':
            # The DS switcher takes signed 8.8 displacement per frame.
            if a[0] or a[1]:
                emit(12, 0, limit(a[0], -1024, 1024))
                emit(12, 1, limit(a[1], -1024, 1024))
            audit['native_task_approximations'].append(name)
        elif any(k in name for k in ('PalUnfaded', 'PalFaded', 'BackupPal', 'BlendParticle', 'FlashAnimTag',
                                     'MusicNotes', 'AnimateGustTornadoPalette', 'GrayscaleParticle')):
            audit['native_task_approximations'].append(name)
        else:
            audit['unhandled_tasks'].append(name)

    def play(op, args):
        name = args[0]
        if name not in sound_ids:
            audit['unresolved_sounds'].append(name)
            return
        seq_id = sound_ids[name]
        pan = lambda s: limit(round(val(s) * (117 / (64 if val(s) < 0 else 63))), -117, 117)
        balance = pan(args[1]) if len(args) > 1 else 0
        if op == 'loopsewithpan':
            emit(25, seq_id, balance, limit(val(args[2]), 1, 255), limit(val(args[3]), 1, 32))
        elif op == 'waitplaysewithpan':
            emit(26, seq_id, balance, limit(val(args[2]), 1, 255))
        elif op.startswith('panse') and len(args) >= 5:
            emit(24, seq_id, balance, pan(args[2]), max(1, abs(pan(args[3]))), limit(val(args[4]), 1, 64))
        else:
            emit(22, seq_id, balance)
        counters['sound_cues'] += 1

    def change_bg(names):
        available = [bg_ids.get(n) for n in names]
        if any(v is None for v in available):
            audit['missing_backgrounds'].extend(k for k, v in zip(names, available) if v is None)
            return
        if len(available) == 1:
            emit(16, available[0], 1)
        else:
            emit(34, *available)
        emit(20)
        counters['background_changes'] += 1

    entry = push(move['entry'], 0, (), initial_regs)
    while pending:
        state = pending.popleft()
        label, i, stack, regs = state
        states[state] = len(events)
        val = source_readers.get('cfru' if label.startswith('CFRU_') else 'rhh', val)
        lines = blocks[label]
        while i < len(lines):
            op, args = parsed(lines[i])
            i += 1
            if op in ('goto', 'call'):
                trail = stack + ((label, i),) if op == 'call' else stack
                if len(trail) > 16:
                    raise ValueError(f"Recursive animation call in {label}")
                jump(push(args[0], 0, trail, regs))
                break
            if op in ('end', 'return'):
                if op == 'return' and stack:
                    caller, pc = stack[-1]
                    jump(push(caller, pc, stack[:-1], regs))
                else:
                    jump(end)
                break
            if op == 'setarg':
                slot = val(args[0])
                regs = regs[:slot] + ((-1, val(args[1])),) + regs[slot + 1:]
                if slot == 7:
                    emit(91, 7, val(args[1]))
                    if val(args[1]) & 0xffff == 0xffff:
                        emit(92, 0, 0, 0, 0, 0)
            elif op == 'choosetwoturnanim':
                emit(86, 0, 0, push(args[0], 0, stack, regs))
                jump(push(args[1], 0, stack, regs))
                break
            elif op.startswith('jump'):
                if op == 'jumpargeq':
                    kind, const = regs[val(args[0])]
                    expected = val(args[1])
                    # The branch inputs are the native DS battle packet, whose
                    # type and terrain numbering differ from the GBA project.
                    if kind == 0:
                        expected = {'TYPE_FIRE': 10, 'TYPE_WATER': 11, 'TYPE_GRASS': 12,
                                    'TYPE_ELECTRIC': 13, 'TYPE_PSYCHIC': 14, 'TYPE_ICE': 15,
                                    'TYPE_FAIRY': 23}.get(args[1], expected)
                    if kind == 9:
                        expected = {'B_TERRAIN_ELECTRIC': 1, 'B_TERRAIN_GRASSY': 2,
                                    'B_TERRAIN_MISTY': 4, 'B_TERRAIN_PSYCHIC': 8}.get(args[1], expected)
                elif op in ('jumprettrue', 'jumpretfalse'):
                    kind, const = regs[8]
                    expected = int(op == 'jumprettrue')
                else:
                    kind = {'jumpifmoveturn': 0, 'jumpifdoublebattle': 3, 'jumpifcontest': 4}.get(op, -1)
                    expected = val(args[0]) if op == 'jumpifmoveturn' else 1
                    const = 0
                if kind >= 0:
                    emit(86, kind, expected, push(args[-1], 0, stack, regs))
                elif expected == const:
                    jump(push(args[-1], 0, stack, regs))
                    break
            elif op == 'delay':
                if val(args[0]) > 0:
                    emit(0, limit(val(args[0]), 1, 255))
            elif op == 'waitforvisualfinish':
                emit(1, 50)
            elif op.startswith('createsprite') or op == 'createdragondartsprite':
                if op == 'createdragondartsprite':
                    length = val(args[-1])
                    use_dreepy, done = mark() + '_dreepy', mark() + '_end'
                    emit(86, 11, 895, use_dreepy)
                    events.append(Cue('ANIM_TAG_AIR_WAVE', 0, 1, (0, 0), (0, 0), length))
                    jump(done)
                    states[use_dreepy] = len(events)
                    events.append(Cue('ANIM_TAG_DREEPY', 0, 1, (0, 0), (0, 0), length))
                    states[done] = len(events)
                    continue
                else:
                    name, role = args[0], val(args[1]) & 3
                    data = args[4:] if op.endswith('ontargets') else args[3:]
                values = list(map(val, data))
                sprite(name, role, values)
                if op.endswith('ontargets'):
                    skip = mark() + '_partner'
                    emit(86, 12, 0, skip)
                    slot = val(args[3])
                    if slot < len(values):
                        values[slot] = 3
                    sprite(name, 3, values)
                    if isinstance(events[-1], Cue):
                        cue = events[-1]
                        events[-1] = replace(cue, role=3 if cue.role == 1 else cue.role,
                                             target=3 if cue.target == 1 else cue.target)
                    states[skip] = len(events)
            elif op in ('createvisualtask', 'createvisualtaskontargets', 'createsoundtask'):
                name = args[0]
                data = args[3:] if op.endswith('ontargets') else args[2:]
                if name in QUERY or name.startswith(('AnimTask_Is', 'AnimTask_Get')):
                    query = QUERY.get(name, 0)
                    loaded = name in ('AnimTask_IsRockfallPillarLoaded', 'AnimTask_IsHailstormRockLoaded')
                    if name not in QUERY and not loaded:
                        audit['skipped_control_queries'].append(name)
                    register = 7 if query in (1, 2, 4, 5, 6, 10) else 0
                    regs = list(regs)
                    regs[register] = regs[8] = (-1, 0) if loaded else (query, 0)
                    regs = tuple(regs)
                elif name == 'SoundTask_PlaySE1WithPanning' and data:
                    play('playsewithpan', data)
                elif name == 'SoundTask_LoopSEAdjustPanning' and len(args) >= 6:
                    play('loopsewithpan', (args[1], args[2], args[-1], args[-2]))
                else:
                    values = list(map(val, data))
                    task(name, values)
                    if op.endswith('ontargets'):
                        skip = mark() + '_task'
                        emit(86, 12, 0, skip)
                        slot = val(args[2])
                        if slot < len(values):
                            values[slot] = 3
                        task(name, values)
                        states[skip] = len(events)
            elif op.startswith(('playse', 'panse', 'waitplayse', 'loopse')):
                play(op, args)
            elif op == 'stopsound':
                emit(89, 0, 0)
            elif op == 'setpan':
                audit['native_task_approximations'].append('setpan')
            elif op == 'waitsound':
                emit(29)
            elif op in ('fadetobg', 'fadetobgfromset', 'changebg'):
                change_bg(args)
            elif op == 'restorebg':
                if bg_ids:
                    emit(18, 0, 1, 20)
            elif op in ('visible', 'invisible'):
                emit(87, val(args[0]) & 3, int(op == 'visible'))
            elif op not in ('monbg', 'clearmonbg', 'monbg_static', 'clearmonbg_static', 'splitbgprio',
                            'splitbgprio_all', 'splitbgprio_foes', 'loadparticle', 'unloadparticle',
                            'unloadspritegfx', 'unloadspritepal', 'unloadallspritepals', 'setalpha', 'blendoff',
                            'waitbgfadein', 'waitbgfadeout'):
                audit['unhandled_ops'].append(op)
        else:
            successor = programs['fallthrough'].get(label)
            if successor:
                jump(push(successor, 0, stack, regs))
            elif stack:
                caller, pc = stack[-1]
                jump(push(caller, pc, stack[:-1], regs))
            else:
                jump(end)
    all_cues = [event for event in events if isinstance(event, Cue)]
    all_cues.extend(cue for event in events if isinstance(event, Burst) for _, cue in event.timed)
    bank, mapping = build_bank(all_cues, textures, audit, source_readers.get(move['source'], val))
    def encode_cue(cue):
        resource, frames = mapping[cue.name, cue.variant]
        flags = cue.role | cue.target << 2 | cue.trajectory << 4 | cue.cycles << 8 | cue.loop << 12
        if cue.along >= 0:
            flags |= (1 << 13) | cue.along << 16
        payload = [resource, flags, xy(*cue.start), xy(*cue.end), xy(*cue.curve), cue.life, len(frames), *frames]
        if cue.motion:
            payload[1] |= 1 << 14
            payload.append(cue.motion)
        return payload
    # Expand state labels after texture key counts and payload widths are known.
    words = [51, 0, particle_id] if bank else []
    fixes, offsets = [], []
    for event in events:
        offsets.append(len(words))
        if isinstance(event, Cue):
            if (event.name, event.variant) in mapping:
                words.extend([85, *encode_cue(event)])
        elif isinstance(event, Burst):
            timed = [(t, c) for t,c in event.timed if (c.name, c.variant) in mapping]
            words.extend([88, len(timed)])
            for t, cue in timed:
                words.extend([t, *encode_cue(cue)])
        elif event[0] == 'double-visible':
            words.extend([86, 3, 0, 4, 87, event[1], event[2]])
        else:
            for value in event:
                if isinstance(value, int):
                    words.append(value)
                else:
                    fixes.append((len(words), value))
                    words.append(0)
    cleanup = len(words)
    words.extend([1, 50, 91, 0, 90])
    if counters['restore_task_bg'] and bg_ids.get('BG_SANDSTORM') is not None:
        words.extend([18, 0, 1, 20])
    if bank:
        words.extend([53, 0])
    words.append(4)
    for offset, dest in fixes:
        target = cleanup if dest == end else offsets[states[dest]]
        words[offset] = target - offset
    audit['unknown_expressions'].extend(expressions)
    for k in audit:
        if isinstance(audit[k], list):
            audit[k] = sorted(set(audit[k]))
    audit.update(counters)
    audit.update(entry=move['entry'], native_words=len(words), source_blocks=len({s[0] for s in states if isinstance(s, tuple)}))
    # The VM exits before the read-only keyframe pool. Store each trajectory
    # once; multiple events can reference the same aligned data with a relative word.
    pool = {}
    for i in range(len(words)):
        data = words[i]
        if isinstance(data, bytes):
            if data not in pool:
                pool[data] = len(words)
                words.extend(v[0] for v in struct.iter_unpack("<I", data))
            words[i] = pool[data] - i
    return pack_words(words), bank, audit


def refresh_task_sprites(rhh, cfru, programs):
    """Record sprites allocated by native GBA tasks and their step callbacks."""
    tags = {}
    for source, path in [('rhh', rhh / 'include/constants/battle_anim.h'), ('cfru', cfru / 'include/battle_anim.h')]:
        source_text = re.sub(r'/\*.*?\*/|//[^\n]*', '', path.read_text(), flags=re.S)
        definitions = dict(re.findall(r'^#define\s+(ANIM_(?:TAG_\w+|SPRITES_START))\s+([^\n]+)', source_text, re.M))
        if source == 'cfru':
            definitions.update(re.findall(r'^\s*\.equ\s+(ANIM_TAG_\w+),\s*(0x[0-9A-Fa-f]+)', (cfru / 'anim_defines.s').read_text(), re.M))
        integer = expression_reader(definitions, set())
        tags[source] = {name: integer(name) for name in sorted(definitions) if name.startswith('ANIM_TAG_') and name != 'ANIM_TAG_COUNT'}
    (ASSETS / 'palette_tags.json').write_text(json.dumps(tags, indent=2) + '\n')
    functions = {}
    for project, files in (('rhh', sorted((rhh / 'src').glob('battle_anim*.c'))),
                           ('cfru', [cfru / 'src/battle_anims.c'])):
        defs = {}
        for path in files:
            source = re.sub(r'/\*.*?\*/|//[^\n]*', '', path.read_text(), flags=re.S)
            for match in re.finditer(r'^\s*(?:static\s+)?(?:void|u8|bool8|s16)\s+(\w+)\s*\([^;{}]*\)\s*\{(.*?)^\}', source, re.S | re.M):
                defs[match[1]] = match[2]
        functions[project] = defs
    output = {}
    for label, lines in programs['blocks'].items():
        project = 'cfru' if label.startswith('CFRU_') else 'rhh'
        for op, args in map(parsed, lines):
            if op != 'createvisualtask' or args[0] in output:
                continue
            name = args[0]
            queue, seen, templates = deque([(name, 0)]), set(), []
            while queue:
                current, depth = queue.popleft()
                if current in seen or depth > 4:
                    continue
                seen.add(current)
                body = functions[project].get(current, functions['rhh'].get(current, ''))
                for template in re.findall(r'(?:CreateSprite\w*|TryLoadSpriteAssets)\s*\(\s*&\s*(\w+)', body):
                    if template not in templates:
                        templates.append(template)
                # A task may create its sprites in a step callback or an explicitly
                # named helper. Exclude engine utilities and unrelated task code.
                for other in re.findall(r'\b(\w+)\b', body):
                    if other in seen or other not in functions[project] or other.startswith('AnimTask_') and not other.startswith(name):
                        continue
                    if other.startswith(('Create', 'Spawn', current, name)) or (other.endswith(('Step', 'Step1', 'Step2')) and 'Task' in other):
                        queue.append((other, depth + 1))
            if templates:
                output[name] = templates
    # Dynamic local templates constructed from donor tags (no C template symbol).
    # Rollout chooses its SpriteTemplate pointer at runtime according to hit number.
    for task in ('AnimTask_Rollout', 'AnimTask_TectonicRageRollout'):
        output[task] = ['gRolloutMudSpriteTemplate', 'gRolloutRockSpriteTemplate']
    output['AnimTask_RolloutPathExplosions'] = ['gRolloutExplosionSpriteTemplate']
    output['Cmd_createdragondartsprite'] = ['ANIM_TAG_DREEPY', 'ANIM_TAG_AIR_WAVE']
    (ASSETS / 'task_sprites.json').write_text(json.dumps(dict(sorted(output.items())), indent=2) + '\n')


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description='Refresh native task sprite dependencies from pinned sources')
    parser.add_argument('rhh', type=Path)
    parser.add_argument('cfru', type=Path)
    args = parser.parse_args()
    programs = json.loads((ROOT / 'res/cfru_data/animation_sources/programs.json').read_text())
    refresh_task_sprites(args.rhh, args.cfru, programs)
