#!/usr/bin/env perl
use v5.24;
use warnings;
use Perl::Standalone::QRCode;

my ($format, $arg) = @ARGV;
die "Usage: $0 png|svg|terminal BYTES or $0 read FILE\n"
    unless @ARGV == 2 && $format =~ /\A(?:png|svg|terminal|read)\z/;

binmode STDOUT, ':raw';
if ($format eq 'read') {
    my $bytes = Perl::Standalone::QRCode->decode_file($arg);
    die "No readable QR code in $arg\n" unless defined $bytes;
    print $bytes;
} else {
    my $qr = Perl::Standalone::QRCode->new($arg);
    if ($format eq 'terminal') {
        binmode STDOUT, ':encoding(UTF-8)';
        print $qr->terminal(invert => 1);
    } else {
        print $qr->$format();
    }
}
