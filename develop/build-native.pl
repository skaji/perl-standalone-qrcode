use v5.24;
use warnings;
use experimental qw(lexical_subs signatures);

use File::Path qw(make_path);
use POSIX ();

my $machine = (POSIX::uname())[4];
my $host = $machine eq 'x86_64' ? 'amd64' : $machine =~ /^(aarch64|arm64)$/ ? 'arm64'
    : die "Unsupported CPU $machine\n";
my $arch = shift // $host;
my $target = $^O . "_$arch";
die "Usage: $0 [amd64|arm64] on Linux or arm64 on macOS\n"
    unless !@ARGV && $target =~ /\A(?:linux_amd64|linux_arm64|darwin_arm64)\z/;
my $mac = $^O eq 'darwin';
my $prefix = $mac || $host eq $arch ? '' : $arch eq 'amd64' ? 'x86_64-linux-gnu-' : 'aarch64-linux-gnu-';
my $cc = $ENV{CC} // ($prefix ? $prefix . 'gcc' : 'cc');
my @flags = qw(-Os -std=c11 -DNDEBUG -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -ffreestanding -fno-builtin -fno-stack-protector
    -ffunction-sections -fdata-sections -fvisibility=hidden -fPIC -fno-math-errno
    -fno-trapping-math -include native/builtins.h);
push @flags, $mac
    ? (qw(-arch arm64 -mmacosx-version-min=11.0 -fno-stack-check -bundle), '-Wl,-dead_strip')
    : (qw(-shared -nostdlib), '-Wl,--gc-sections,-z,now,-z,relro,-z,noexecstack,--build-id=none,-s');

my sub capture (@cmd) {
    open my $fh, '-|', @cmd or die "Run @cmd: $!";
    local $/;
    my $result = <$fh>;
    close $fh or die "Failed: @cmd\n";
    return $result;
}

my sub build ($name, @args) {
    my $file = "native-build/$name-$target";
    system($cc, @flags, 'native/memory.c', "native/$name.c", @args, '-o', $file) == 0
        or die "Build $file failed\n";
    my ($exports, $imports);
    if ($mac) {
        my $libs = capture('otool', '-L', $file);
        die "Unexpected library: $libs" if $libs =~ /^\s+(?!\/usr\/lib\/libSystem\.B\.dylib)/m;
        $exports = capture('nm', '-gjU', $file);
        $imports = capture('nm', '-uj', $file);
        $imports =~ s/^dyld_stub_binder\n//mg;
        s/^_//mg for $exports, $imports;
    } else {
        my $dynamic = capture($prefix . 'readelf', '-dW', $file);
        die "Unexpected dependency: $dynamic" if $dynamic =~ /NEEDED|VERNEED|TEXTREL/;
        $exports = capture($prefix . 'nm', '-D', '--defined-only', '-j', $file);
        $imports = capture($prefix . 'nm', '-D', '-uj', $file);
    }
    my $encoder = $name eq 'encoder';
    die "Unexpected exports: $exports" unless join(' ', sort split ' ', $exports)
        eq ($encoder ? 'qr_encode' : 'qr_decode qr_decode_gray');
    die "Unexpected imports: $imports" unless join(' ', sort split ' ', $imports)
        eq ($encoder ? '' : 'calloc free malloc realloc');
    say "$file: " . (-s $file) . " bytes";
}

make_path('native-build');
build('encoder', '-Inative/qrcodegen', 'native/qrcodegen/qrcodegen.c');
build('decoder', qw(-Inative/quirc -Inative/stb -DQUIRC_MAX_REGIONS=1024), glob 'native/quirc/*.c');
