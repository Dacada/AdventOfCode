const std = @import("std");

fn VectorizedMD5(p_lanes: comptime_int) type {
    const Vec = struct {
        fn Type(T: type, lanes: comptime_int) type {
            return if (lanes == 1)
                T
            else
                @Vector(lanes, T);
        }
    };

    return struct {
        const lanes = p_lanes;

        const Word = Vec.Type(u32, lanes);
        const Byte = Vec.Type(u8, lanes);
        const Shift = Vec.Type(u5, lanes);

        const State = [4]Word;
        const Block = [16]Word;
        const Digest = [32]Byte;

        inline fn broadcast(V: type, value: if (lanes == 1) V else @typeInfo(V).vector.child) V {
            return if (lanes == 1) value else @splat(value);
        }

        const T: [64]u32 = .{
            0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
            0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
            0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
            0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
            0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
            0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
            0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
            0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
        };

        const S: [4][4]u5 = .{
            .{ 7, 12, 17, 22 },
            .{ 5, 9, 14, 20 },
            .{ 4, 11, 16, 23 },
            .{ 6, 10, 15, 21 },
        };

        const ABCD: [4]u32 = .{ 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };

        const Transform = fn (Word, Word, Word) callconv(.@"inline") Word;
        const Step = fn (*Word, Word, Word, Word, Word, u5, u32) callconv(.@"inline") void;

        const offsets: [4]u32 = .{ 0, 1, 5, 0 };
        const strides: [4]u32 = .{ 1, 5, 3, 7 };

        inline fn F(X: Word, Y: Word, Z: Word) Word {
            return (X & Y) | (~X & Z);
        }

        inline fn G(X: Word, Y: Word, Z: Word) Word {
            return (X & Z) | (Y & ~Z);
        }

        inline fn H(X: Word, Y: Word, Z: Word) Word {
            return X ^ Y ^ Z;
        }

        inline fn I(X: Word, Y: Word, Z: Word) Word {
            return Y ^ (X | ~Z);
        }

        fn makeStep(comptime transform: Transform) Step {
            return struct {
                inline fn step(a: *Word, b: Word, c: Word, d: Word, x: Word, s: u5, ac: u32) void {
                    a.* +%= transform(b, c, d) +% x +% broadcast(Word, ac);
                    a.* = std.math.rotl(Word, a.*, s);
                    a.* +%= b;
                }
            }.step;
        }

        const steps: [4]Step = .{ makeStep(F), makeStep(G), makeStep(H), makeStep(I) };

        fn initialize() State {
            var state: State = undefined;
            inline for (0..4) |i| {
                state[i] = broadcast(Word, ABCD[i]);
            }
            return state;
        }

        fn prepare(inputs: [lanes][]const u8) ?Block {
            var block: Block = undefined;

            inline for (inputs, 0..) |input, lane| {
                if (input.len > 55) return null;

                var words: [16]u32 = @splat(0);

                const bytes = std.mem.asBytes(&words);
                @memcpy(bytes[0..input.len], input);
                bytes[input.len] = 0x80;

                for (words[0..14]) |*word| {
                    word.* = std.mem.littleToNative(u32, word.*);
                }

                words[14] = @intCast(input.len * 8);

                for (words, 0..) |word, i| {
                    if (lanes == 1) {
                        block[i] = word;
                    } else {
                        block[i][lane] = word;
                    }
                }
            }

            return block;
        }

        fn compress(state: *State, block: Block) void {
            var work: [4]Word = state.*;

            inline for (0..4) |i| {
                inline for (0..16) |j| {
                    const b = (offsets[i] + strides[i] * j) % 16;
                    const t = i * 16 + j;

                    steps[i](
                        &work[(4 - j % 4) % 4],
                        work[(5 - j % 4) % 4],
                        work[(6 - j % 4) % 4],
                        work[(7 - j % 4) % 4],
                        block[b],
                        S[i][j % 4],
                        T[t],
                    );
                }
            }

            inline for (0..4) |i| {
                state[i] +%= work[i];
            }
        }

        fn hexDigit(n: Byte) Byte {
            const ascii = n + broadcast(Byte, '0');
            const offset = broadcast(Byte, 'a' - '0' - 10);
            const predicate = n > broadcast(Byte, 9);

            return switch (@typeInfo(Byte)) {
                .vector => |v| @select(v.child, predicate, ascii + offset, ascii),
                else => if (predicate) ascii + offset else ascii,
            };
        }

        fn digest(state: State) Digest {
            var result: Digest = undefined;

            inline for (0..4) |i| {
                inline for (0..4) |j| {
                    const byte: Byte = @truncate(state[i] >> broadcast(Shift, j * 8));
                    result[i * 8 + j * 2] = hexDigit(byte >> broadcast(Shift, 4));
                    result[i * 8 + j * 2 + 1] = hexDigit(byte & broadcast(Byte, 0x0f));
                }
            }

            return result;
        }

        fn prepare_rehash(state: State) Block {
            var block: Block = @splat(broadcast(Word, 0));

            inline for (0..4) |i| {
                inline for (0..4) |j| {
                    const byte: Byte = @truncate(state[i] >> broadcast(Shift, j * 8));

                    const hi: Word = @intCast(hexDigit(byte >> broadcast(Shift, 4)));
                    const lo: Word = @intCast(hexDigit(byte & broadcast(Byte, 0xf)));

                    const word_index = i * 2 + j / 2;
                    const bit_offset = broadcast(Shift, (j % 2) * 16);
                    const ascii_pair = hi | (lo << broadcast(Shift, 8));

                    block[word_index] |= ascii_pair << bit_offset;
                }
            }

            block[8] = broadcast(Word, 0x80);
            block[14] = broadcast(Word, 256);

            return block;
        }
    };
}

const ScalarMD5CAbi = struct {
    const MD5 = VectorizedMD5(1);

    fn initialize(state: *[4]u32) callconv(.c) void {
        state.* = MD5.initialize();
    }

    fn prepare(block: *[16]u32, data: [*]const u8, len: usize) callconv(.c) bool {
        block.* = MD5.prepare(.{data[0..len]}) orelse return false;
        return true;
    }

    fn compress(state: *[4]u32, block: *const [16]u32) callconv(.c) void {
        MD5.compress(state, block.*);
    }

    fn digest(digest_: *[32]u8, state: *const [4]u32) callconv(.c) void {
        digest_.* = MD5.digest(state.*);
    }

    fn prepare_rehash(block: *[16]u32, state: *const [4]u32) callconv(.c) void {
        block.* = MD5.prepare_rehash(state.*);
    }

    fn register() void {
        @export(&initialize, .{ .name = "aoc_md5_initialize" });
        @export(&prepare, .{ .name = "aoc_md5_prepare" });
        @export(&compress, .{ .name = "aoc_md5_compress" });
        @export(&digest, .{ .name = "aoc_md5_digest" });
        @export(&prepare_rehash, .{ .name = "aoc_md5_prepare_rehash" });
    }
};

fn VectorizedMD5CAbi(lanes: comptime_int) type {
    const MD5 = VectorizedMD5(lanes);
    const initialize_name = std.fmt.comptimePrint("aoc_md5_{d}_initialize", .{lanes});
    const prepare_name = std.fmt.comptimePrint("aoc_md5_{d}_prepare", .{lanes});
    const compress_name = std.fmt.comptimePrint("aoc_md5_{d}_compress", .{lanes});
    const digest_name = std.fmt.comptimePrint("aoc_md5_{d}_digest", .{lanes});
    const prepare_rehash_name = std.fmt.comptimePrint("aoc_md5_{d}_prepare_rehash", .{lanes});

    const impls = struct {
        fn initialize(state: *[4][lanes]u32) callconv(.c) void {
            if (lanes == 1) {
                return ScalarMD5CAbi.initialize(@ptrCast(state));
            }

            const internal = MD5.initialize();

            inline for (0..4) |i| {
                state[i] = internal[i];
            }
        }

        fn prepare(block: *[16][lanes]u32, data: *const [lanes][*c]const u8, len: *const [lanes]usize) callconv(.c) bool {
            if (lanes == 1) {
                return ScalarMD5CAbi.prepare(@ptrCast(block), data[0], len[0]);
            }

            var inputs: [lanes][]const u8 = undefined;

            for (0..lanes) |i| {
                inputs[i] = data[i][0..len[i]];
            }

            const internal = MD5.prepare(inputs) orelse return false;

            inline for (0..16) |i| {
                block[i] = internal[i];
            }

            return true;
        }

        fn compress(state: *[4][lanes]u32, block: *const [16][lanes]u32) callconv(.c) void {
            if (lanes == 1) {
                return ScalarMD5CAbi.compress(@ptrCast(state), @ptrCast(block));
            }

            var internal_state: [4]MD5.Word = undefined;
            var internal_block: [16]MD5.Word = undefined;

            inline for (0..4) |i| {
                internal_state[i] = state[i];
            }

            inline for (0..16) |i| {
                internal_block[i] = block[i];
            }

            MD5.compress(&internal_state, internal_block);

            inline for (0..4) |i| {
                state[i] = internal_state[i];
            }
        }

        fn digest(digest_: *[32][lanes]u8, state: *const [4][lanes]u32) callconv(.c) void {
            if (lanes == 1) {
                return ScalarMD5CAbi.digest(@ptrCast(digest_), @ptrCast(state));
            }

            var internal_state: [4]MD5.Word = undefined;

            inline for (0..4) |i| {
                internal_state[i] = state[i];
            }

            const internal_digest = MD5.digest(internal_state);

            inline for (0..32) |i| {
                digest_[i] = internal_digest[i];
            }
        }

        fn prepare_rehash(block: *[16][lanes]u32, state: *const [4][lanes]u32) callconv(.c) void {
            if (lanes == 1) {
                return ScalarMD5CAbi.prepare_rehash(@ptrCast(block), @ptrCast(state));
            }

            var internal_state: [4]MD5.Word = undefined;

            inline for (0..4) |i| {
                internal_state[i] = state[i];
            }

            const internal_block = MD5.prepare_rehash(internal_state);

            inline for (0..16) |i| {
                block[i] = internal_block[i];
            }
        }
    };

    return struct {
        fn register() void {
            @export(&impls.initialize, .{ .name = initialize_name });
            @export(&impls.prepare, .{ .name = prepare_name });
            @export(&impls.compress, .{ .name = compress_name });
            @export(&impls.digest, .{ .name = digest_name });
            @export(&impls.prepare_rehash, .{ .name = prepare_rehash_name });
        }
    };
}

comptime {
    ScalarMD5CAbi.register();
    VectorizedMD5CAbi(1).register();
    VectorizedMD5CAbi(4).register();
    VectorizedMD5CAbi(8).register();
    VectorizedMD5CAbi(16).register();
}
