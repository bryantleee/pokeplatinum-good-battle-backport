"""Lower GBA battler controllers to asynchronously played DS keyframes.

Source positions are pixels and source affine unit is 0x100. In particular a
GBA affine scale of 128 draws at twice the ordinary size. The DS interpreter
converts scale after interpolation, each frame, to preserve that curve.
"""

import math

POSITION, SCALE, ROTATE, TINT, BACKGROUND = range(1, 6)
FLOOR, TAG_TINT, ALPHA = 8, 9, 10
MIRROR_X, MIRROR_Y, ATTACKER_FACING, RELATIVE = (1 << n for n in range(8, 12))
X_ONLY, Y_ONLY, RESTORE_END, ANCHOR_FEET = (1 << n for n in range(12, 16))


def track(emit, channel, role, keys, *, repeat=1, flags=0, color=0):
    if not keys or repeat < 1:
        return
    if not 0 <= role <= 8 or len(keys) > 65535 or repeat > 65535:
        raise ValueError(f"Invalid animation track role, length or repeat: {role}, {len(keys)}, {repeat}")
    words = [91, channel | role << 4 | flags | (color & 0xffff) << 16, len(keys) | repeat << 16]
    for ticks, x, y in keys:
        if channel in {TINT, BACKGROUND, TAG_TINT}:
            y &= 0x7fff  # donors sometimes spell opaque white as 0xffff
        if ticks < 0 or ticks > 65535 or not -32768 <= x <= 32767 or not -32768 <= y <= 32767:
            raise ValueError(f"Invalid movement key: {(ticks, x, y)}")
        words.extend((ticks, (x & 0xffff) | (y & 0xffff) << 16))
    emit(*words)


def raw_affine(emit, role, deltas, repeat=1, anchor=True):
    x = y = 256
    keys = [(0, x, y)]
    for dx, dy, ticks in deltas:
        x += dx * ticks
        y += dy * ticks
        keys.append((ticks, x, y))
    track(emit, SCALE, role, keys, repeat=repeat, flags=RESTORE_END | (ANCHOR_FEET if anchor else 0))


def tint(emit, mask, keys, *, color, repeat=1):
    if mask & 0x780:
        mask |= 0x1e  # alternate flags for the four actual battler slots
    for channel, role, bit in ((BACKGROUND, 0, 1), (TINT, 0, 2), (TINT, 1, 4), (TINT, 2, 8), (TINT, 3, 16)):
        if mask & bit:
            track(emit, channel, role, [(key[0], min(16, max(0, key[1])), key[2] if len(key) > 2 else color) for key in keys],
                  repeat=repeat)


def flash_sequence(delay, phases, color1, alpha1, color2, alpha2):
    keys = []
    for i in range(phases + 1):
        color, alpha = (color1, alpha1) if i % 2 == 0 else (color2, alpha2)
        keys.extend(((0, alpha, color), (max(1, delay + 1), alpha, color)))
    keys.append((0, 0, 0))
    return keys


def fade_step(delay):
    # GBA negative delays increase the amount blended per frame.
    return delay + 1 if delay >= 0 else 1 / (1 - delay)


def fade(emit, mask, delay, start, finish, color):
    duration = max(1, math.ceil(abs(finish - start) * fade_step(delay)))
    tint(emit, mask, [(0, start), (duration, finish)], color=color)


def shake(emit, role, x, y, count, interval, *, negative=True, relative=False):
    if count < 1 or not (x or y):
        return
    # Source switches displacement immediately, then holds it for delay+1 frames.
    # For odd counts, include the last positive half-cycle before restoring.
    other = (-x, -y) if negative else (0, 0)
    keys = []
    repeat = count // 2 if count % 2 == 0 else 1
    for i in range(count // repeat):
        a, b = (x, y) if i % 2 == 0 else other
        keys.extend(((0, a, b), (interval, a, b)))
    track(emit, POSITION, role, keys, repeat=repeat, flags=RESTORE_END | (RELATIVE if relative else 0))


def wave_points(frames, evaluate):
    # Preserve integer-rounded key positions; fold only exactly collinear runs.
    keys = [(0, *evaluate(0))]
    for t in range(1, frames + 1):
        value = evaluate(t)
        if len(keys) > 1:
            duration, x, y = keys[-1]
            _, previous_x, previous_y = keys[-2]
            if x - previous_x == (value[0] - x) * duration and y - previous_y == (value[1] - y) * duration:
                keys[-1] = (duration + 1, *value)
                continue
        keys.append((1, *value))
    return keys


def visible(emit, role, show):
    emit('double-visible' if role >= 2 else 87, role, int(show))


def approximated(audit, name):
    if audit is not None:
        audit['native_task_approximations'].append(name)


def render_controller(name, role, args, emit, callfunc, palette, audit=None):
    a = list(args) + [0] * 8
    if 'SlideMonToOriginalPos' in name:
        target = (2 if 'Partner' in name else 0) + int(bool(a[0]))
        axes = {0: 0, 1: X_ONLY, 2: Y_ONLY}.get(a[1], 0)
        track(emit, POSITION, target, [(max(1, a[2]), 0, 0)], flags=axes)
    elif 'SlideMonToOffset' in name:
        target = (2 if 'Partner' in name else 0) + int(bool(a[0]))
        flags = MIRROR_X | (MIRROR_Y if a[3] else 0)
        if 'AndBack' in name:
            flags |= RELATIVE | (RESTORE_END if a[5] else 0)
        track(emit, POSITION, target, [(max(1, a[4]), a[1], a[2])], flags=flags)
    elif name == 'gHorizontalLungeSpriteTemplate':
        track(emit, POSITION, 0, [(a[0], a[0] * a[1], 0), (a[0], 0, 0)], flags=MIRROR_X | RELATIVE | X_ONLY)
    elif name == 'gVerticalDipSpriteTemplate':
        track(emit, POSITION, a[2], [(a[0], 0, a[0] * a[1]), (a[0], 0, 0)], flags=RELATIVE | Y_ONLY)
    elif name == 'gSimplePaletteBlendSpriteTemplate':
        fade(emit, *a[:5])
    elif name == 'gComplexPaletteBlendSpriteTemplate':
        flags, delay, pulses, color1, alpha1, color2, alpha2 = a[:7]
        tint(emit, flags, flash_sequence(delay, pulses, color1, alpha1, color2, alpha2), color=0)
    elif name == 'gBowMonSpriteTemplate':
        if a[0] == 0:
            track(emit, POSITION, 0, [(6, -12, 0)], flags=MIRROR_X | RELATIVE | X_ONLY)
            track(emit, ROTATE, 0, [(6, 0, 0), (4, -3072, 0)], flags=MIRROR_X | ANCHOR_FEET)
        elif a[0] == 1:
            track(emit, POSITION, 0, [(4, 12, 0)], flags=MIRROR_X | RELATIVE | X_ONLY)
        elif a[0] == 2:
            track(emit, ROTATE, 0, [(0, -3072, 0), (9, -3072, 0), (3, 0, 0)], flags=MIRROR_X | ANCHOR_FEET)
    elif name == 'gShakeMonOrPlatformSpriteTemplate':
        extent, delay, duration, which = a[:4]
        if which < 2:
            callfunc(68, extent if which == 0 else 0, extent if which else 0, max(1, delay), max(1, duration // 2), 1, 1)
        else:
            for actor in (0, 1) if a[4] == 2 else (a[4],):
                shake(emit, actor, extent if which == 2 else 0, extent if which == 3 else 0, duration, max(1, delay))
    else:
        return False
    return True


# (role, repeat, signed affine deltas per tick). See the donor tables in
# battle_anim_new.c, battle_anim_effects_2.c and battle_anim_effects_3.c.
AFFINES = {
    'AnimTask_SquishTarget': (1, 1, [(0, 64, 16), (0, 0, 64), (0, -64, 16)]),
    'AnimTask_SquishTargetShort': (1, 1, [(0, 64, 4), (0, 0, 16), (0, -64, 4)]),
    'AnimTask_ShellSmashShrinkAttacker': (1, 1, [(64, 64, 16), (0, 0, 48), (-64, -64, 16)]),
    'AnimTask_GrowAndShrink': (0, 1, [(-4, -5, 12), (0, 0, 24), (4, 5, 12)]),
    'AnimTask_StockpileDeformMon': (0, 2, [(8, -8, 12), (-16, 16, 12), (8, -8, 12)]),
    'AnimTask_DefenseCurlDeformMon': (0, 3, [(-12, 20, 8), (12, -20, 8)]),
    'AnimTask_SpitUpDeformMon': (0, 1, [(0, 6, 20), (0, 0, 20), (0, -18, 6), (-18, -18, 3), (0, 0, 15), (4, 4, 13)]),
    'AnimTask_StretchTargetUp': (1, 1, [(10, -13, 10), (-10, 13, 10)]),
}


def render_task(name, args, emit, callfunc, palette, audit=None):
    a = list(args) + [0] * 10
    if name in ('AnimTask_ShakeMon', 'AnimTask_ShakeMon2', 'AnimTask_ShakeMonInPlace'):
        role, x, y, count, delay = a[:5]
        shake(emit, role, x, y, count, max(1, delay + 1),
              negative=name != 'AnimTask_ShakeMon', relative=name.endswith('InPlace'))
    elif name == 'AnimTask_DynamaxGrowth':
        grow, change = (32, -4) if a[0] else (64, -2)
        raw_affine(emit, 0, [(change, change, grow), (0, 0, grow), (16, 16, 8)])
    elif name in AFFINES:
        role, repeat, deltas = AFFINES[name]
        raw_affine(emit, role, deltas, repeat)
        if name == 'AnimTask_StretchTargetUp':
            shake(emit, 1, 4, 0, 20, 1)
    elif name == 'AnimTask_ScaleMonAndRestore':
        dx, dy, duration, role = a[:4]
        raw_affine(emit, role, [(dx, dy, duration), (-dx, -dy, duration)], anchor=False)
    elif name == 'AnimTask_UproarDistortion':
        raw_affine(emit, a[0], [(-12, 8, 4), (20, -20, 4), (-8, 12, 4)])
    elif name == 'AnimTask_RockMonBackAndForth':
        role, cycles, speed = a[:3]
        rate = min(2, max(0, speed))
        frames = 8 - 2 * rate
        for channel, dx in ((POSITION, frames * (rate + 2)), (ROTATE, -frames * (256 + rate * 128))):
            track(emit, channel, role, [(frames, dx, 0), (frames * 2, -dx, 0), (frames, 0, 0)],
                  repeat=cycles, flags=MIRROR_X | (X_ONLY if channel == POSITION else ANCHOR_FEET))
    elif name == 'AnimTask_RotateMonSpriteToSide':
        frames, speed, role, mode = a[:4]
        angle = max(-32768, min(32767, -speed * frames))
        keys = [(frames, angle, 0)]
        if mode == 1:
            keys = [(0, angle, 0), (frames, 0, 0)]
        elif mode == 2:
            keys.append((frames, 0, 0))
        track(emit, ROTATE, role, keys, flags=MIRROR_X | ANCHOR_FEET)
    elif name.startswith('AnimTask_TranslateMonElliptical'):
        role, width, height, cycles, speed = a[:5]
        frames = 256 >> min(5, max(0, speed))
        def position(t):
            angle = math.tau * t / frames
            return round(math.sin(angle) * width), height - round(math.cos(angle) * height)
        track(emit, POSITION, role, wave_points(frames, position), repeat=cycles,
              flags=(MIRROR_X | ATTACKER_FACING) if name.endswith('RespectSide') else 0)
    elif name == 'AnimTask_SwayMon':
        axis, amplitude, increment, sways, role = a[:5]
        if increment:
            duration = math.ceil(32768 * sways / abs(increment))
            def position(t):
                value = round(math.sin(math.tau * increment * t / 65536) * amplitude)
                return (0, abs(value)) if axis else (value, 0)
            flags = MIRROR_Y | Y_ONLY if axis else MIRROR_X | ATTACKER_FACING | X_ONLY
            track(emit, POSITION, role, wave_points(duration, position), flags=flags | RESTORE_END)
    elif name == 'AnimTask_WindUpLunge':
        role, distance, amplitude, windup, pause, lunge, duration = a[:7]
        if windup:
            def position(t):
                return round(distance * t / windup), round(math.sin(math.pi * t / windup) * amplitude)
            keys = wave_points(windup, position) + [(pause, distance, 0), (duration, distance + lunge, 0)]
            track(emit, POSITION, role, keys, flags=MIRROR_X | ATTACKER_FACING)
    elif name == 'AnimTask_BlendParticle':
        tag, delay, start, finish, color = a[:5]
        duration = max(1, math.ceil(abs(finish - start) * fade_step(delay)))
        track(emit, TAG_TINT, 0, [(0, start, color), (duration, finish, color)], color=tag)
    elif name == 'AnimTask_FlashAnimTagWithColor':
        tag, delay, phases, color1, alpha1, color2, alpha2 = a[:7]
        track(emit, TAG_TINT, 0, flash_sequence(delay, phases, color1, alpha1, color2, alpha2), color=tag)
    elif name == 'AnimTask_BlendPalInAndOutByTag':
        tag, color, strength, delay, pulses = a[:5]
        duration = max(1, delay) * strength
        track(emit, TAG_TINT, 0, [(0, 0, color), (duration, strength, color), (duration, 0, color)],
              repeat=pulses, color=tag)
    elif name == 'AnimTask_BlendBattleAnimPal':
        fade(emit, *a[:5])
    elif name == 'AnimTask_BlendBattleAnimPalExclude':
        mask = (29, 27, 28, 26, 25, 31, 22, 14)[a[0] & 7]
        fade(emit, mask, *a[1:5])
    elif name == 'AnimTask_BlendColorCycle':
        mask, delay, phases, low, high, color = a[:6]
        keys = [(0, 0)]
        for i in range(phases):
            goal = 0 if i == phases - 1 and phases > 1 else high if i % 2 == 0 else low
            keys.append((max(1, math.ceil(abs(keys[-1][1] - goal) * fade_step(delay))), goal))
        tint(emit, mask, keys, color=color)
    elif name == 'AnimTask_BlendNonAttackerPalettes':
        fade(emit, 29, *a[:4])
    elif name == 'AnimTask_BlendMonInAndOut':
        role, color, strength, delay, repeats = a[:5]
        ticks = max(1, delay) * strength
        tint(emit, 2 << role, [(ticks, strength), (ticks, 0)], repeat=repeats, color=color)
    elif name == 'AnimTask_HardwarePaletteFade':
        # GBA BLDCNT bits 6/7 select brighten/darken, targets differ from DS layers.
        fade(emit, 31, a[1], a[2], a[3], 0 if a[0] & 64 else 0x7fff)
        approximated(audit, name)
    elif name == 'AnimTask_SetGrayscaleOrOriginalPal':
        emit(91, 11, 2 << a[0], int(not a[1]))
    elif name == 'AnimTask_InvertScreenColor':
        # Unlike F_PAL_*, the donor uses the target partner in bit 3 here.
        mask = (a[0] & 7) | ((a[0] & 8) << 1) | ((a[0] & 16) >> 1)
        emit(91, 11, mask, 2)
    elif name == 'AnimTask_MetallicShine':
        if not a[1]:
            emit(91, 11, 2, 1)
        tint(emit, 2, [(4, 4), (5, 12), (9, 0), (5, 11), (10, 0)], color=a[2] if a[1] else 0x7fff)
        approximated(audit, name)  # native palette sheen instead of GBA sprite-masked scanlines
    elif name in ('AnimTask_AllBattlersInvisible', 'AnimTask_AllBattlersVisible', 'AnimTask_AllBanksVisible'):
        for role in range(4):
            visible(emit, role, not name.endswith('Invisible'))
    elif name in ('AnimTask_AllBattlersInvisibleExceptAttackerAndTarget', 'AnimTask_AllBanksInvisibleExceptAttackerAndTarget'):
        for role in (2, 3):
            visible(emit, role, False)
    elif name == 'AnimTask_SetAllNonAttackersInvisiblity':
        for role in (1, 2, 3):
            visible(emit, role, not a[0])
    elif name == 'AnimTask_StatusClearedEffect':
        emit(91, 12, 1, 0)
        emit(91, 12, 2, a[0])
        approximated(audit, name)  # Platinum Refresh's two emitted particle layers replace the GBA OBJ-window mask
    elif name == 'AnimTask_SetAttackerInvisibleWaitForSignal':
        emit(91, 12, 0, 0)
    elif name == 'AnimTask_ScaryFace':
        emit(91, 12, 3, 0)
        approximated(audit, name)  # Platinum's original animated Scary Face eyes
    elif name == 'AnimTask_ExtrasensoryDistortion':
        if a[0] == 0:
            emit(91, 12, 4, 0)  # the native distortion runs all three scanline phases in one asynchronous task
        approximated(audit, name)
    elif name == 'AnimTask_PositionFissureBgOnBattler':
        emit(91, 12, 5, ((a[2] & 0xffff) << 16) | (a[0] & 3))
    elif name == 'AnimTask_StartSlidingBg':
        emit(91, 6, a[0], a[1], int(bool(a[2])), a[3])
    elif name in ('AnimTask_AttackerFadeToInvisible', 'AnimTask_AttackerFadeFromInvisible', 'AnimTask_InitAttackerFadeFromInvisible'):
        if name == 'AnimTask_AttackerFadeToInvisible':
            frames = [(0, 31, 0), (16 * (a[0] + 1), 0, 0)]
        elif name == 'AnimTask_AttackerFadeFromInvisible':
            visible(emit, 0, True)
            frames = [(0, 0, 0), (16 * (a[0] + 1), 31, 0)]
        else:
            frames = [(0, 0, 0)]
        track(emit, ALPHA, 0, frames)
    elif name == 'AnimTask_HorizontalShake':
        role, intensity, length = a[:3]
        extent = (intensity or 5) + 3
        if not intensity:
            approximated(audit, name)  # donors may calculate the extent from live damage
        phases = [(extent, length)] + [(v, 4) for v in range(extent - 1, 0, -1)]
        keys = []
        for strength, count in phases:
            dx = strength if role == 5 else (strength + 1) // 2
            other = -strength if role == 5 else -(strength // 2)
            for i in range(count):
                x = dx if i % 2 == 0 else other
                keys.extend(((0, x, 0), (2, x, 0)))
        for actor in range(4) if role == 4 else (0 if role == 5 else role,):
            track(emit, FLOOR if role == 5 else POSITION, actor, keys, flags=X_ONLY | RESTORE_END)
    elif name == 'AnimTask_ShakeBattlePlatforms':
        callfunc(68, a[0], a[1], a[3] + 1, max(1, a[2] // 2), 1, 1)
        approximated(audit, name)
    elif name in ('AnimTask_ShakeTargetBasedOnMovePowerOrDmg', 'AnimTask_ShakeTargetPartnerBasedOnMovePowerOrDmg'):
        duration = a[1] + 1
        keys = []
        for i in range(a[2]):
            x = (1 if i % 2 == 0 else -1) if a[3] else 0
            y = 1 if a[4] and i % 2 == 0 else 0
            keys.extend(((duration, keys[-1][1] if keys else 0, keys[-1][2] if keys else 0), (0, x, y)))
        track(emit, POSITION, 3 if 'Partner' in name else 1, keys, flags=RESTORE_END | RELATIVE | (2 if a[0] else 1) << 16)
    elif name == 'AnimTask_Splash':
        raw_affine(emit, a[0], [(-6, 4, 8), (10, -10, 8), (-4, 6, 8)], a[1])
        track(emit, POSITION, a[0], [(8, 0, 0), (8, 0, -24), (8, 0, 0)], repeat=a[1], flags=Y_ONLY)
    elif name in ('AnimTask_ExtremeSpeedMonReappear', 'AnimTask_VoltTackleAttackerReappear'):
        visible(emit, 0, True)
        # Native opacity zero handles the same visible/invisible flicker safely.
        keys = []
        for i in range(14):
            alpha = 31 if i % 2 == 0 else 0
            keys.extend(((0, alpha, 0), (2, alpha, 0)))
        keys.append((0, 31, 0))
        track(emit, ALPHA, 0, keys)
        if 'VoltTackle' in name:
            approximated(audit, name)
    elif name == 'AnimTask_FlailMovement':
        role = a[0]
        keys = []
        for strength in (2048, 2048, 1536, 1024, 512):
            frames = strength // 512
            keys.extend(((frames, strength, 0), (frames * 2, -strength, 0), (frames, 0, 0)))
        track(emit, ROTATE, role, keys, flags=ANCHOR_FEET)
        approximated(audit, name)
    elif name == 'AnimTask_TeeterDanceMovement':
        def position(t):
            slow = round(32 * math.sin(math.tau * t / 128)) if t < 128 else 0
            fast = round(8 * math.sin(math.tau * t / 32))
            return slow + fast, 0
        track(emit, POSITION, 0, wave_points(128, position), flags=MIRROR_X | X_ONLY)
    elif name == 'AnimTask_HelpingHandAttackerMovement':
        track(emit, POSITION, 0, [(13, 0, 0), (6, 18, 0), (6, 0, 0), (2, 0, 0), (6, 18, 0), (6, 0, 0)],
              flags=MIRROR_X | X_ONLY | RELATIVE)
        approximated(audit, name)  # in doubles the source additionally faces the nearer partner slot
    elif name == 'AnimTask_TwinkleTackleLaunch':
        # These are the original per-tick home-run velocities; integrate from
        # the target's actual doubles position and mirror both axes by side.
        x_steps = [3, 3, 3, 3, 3, 3, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1]
        y_steps = [-4, -4, -4, -4, -4, -3, -3, -2, -2, -1, -1, -1, -1, -1, -1, -1, 0, -1, 0, -1, 0, -1, 0, 0, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, 0]
        duration = max(1, a[0] + 1)
        positions = wave_points(min(duration, len(x_steps)), lambda t: (-sum(x_steps[:t]), -sum(y_steps[:t])))
        positions.append((max(1, duration - len(x_steps) + 5), *positions[-1][1:]))
        track(emit, POSITION, 1, positions, flags=MIRROR_X | MIRROR_Y | RESTORE_END)
        target = 384 + 24 * (duration - 1)
        track(emit, SCALE, 1, [(0, 384, 384), (duration - 1, target, target), (6, target, target)], flags=RESTORE_END)
        # Each GBA angular unit wraps at 16 bits. Sampling signed endpoints
        # at the wrap preserves turns instead of interpolating across zero.
        angles = wave_points(duration - 1, lambda t: (((t * 3072 + 32768) & 65535) - 32768, 0))
        angles.append((6, angles[-1][1], 0))
        track(emit, ROTATE, 1, angles, flags=MIRROR_X | RESTORE_END)
        track(emit, ALPHA, 1, [(0, 31, 0), (duration - 1, 31, 0), (0, 0, 0), (6, 0, 0), (0, 31, 0)])
    elif name == 'AnimTask_RotateVertically':
        plans = []
        for angle in (32766, 8191):
            packet = []
            duration = math.ceil(angle / max(1, abs(a[1])))
            track(lambda *w: packet.extend(w), ROTATE, a[0], [(duration, angle, 0), (75, angle, 0), (duration, 0, 0)],
                  flags=ANCHOR_FEET if angle == 8191 else 0)
            plans.append(packet)
        foe, player = plans
        # Branch offsets count words from the displacement itself.
        emit(86, 1 if a[0] else 2, 1, len(foe) + 3)
        emit(*foe)
        emit(15, len(player) + 1)
        emit(*player)
    elif name == 'AnimTask_DigDownMovement':
        if a[0]:
            visible(emit, 0, False)
        else:
            # Func_BattlerPartialDraw takes two reserved words before its step and interval.
            callfunc(67, 2, 0, 0, 2, 1)
        approximated(audit, name)
    elif name == 'AnimTask_SnatchOpposingMonMove':
        callfunc(71, 8)
        approximated(audit, name)
    elif name == 'AnimTask_GrowTarget':
        track(emit, SCALE, 1, [(0, 208, 208), (120, 208, 208)], flags=RESTORE_END | ANCHOR_FEET)
    else:
        return False
    return True
