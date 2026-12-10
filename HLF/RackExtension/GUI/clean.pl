# Copyright 2012 Blamsoft, Inc.

use strict;
use warnings;
use File::Find;
use constant true => 1;
use constant false => 0;
use constant version => "1.0.3";

if ($ARGV[0] and $ARGV[0] eq "-v") {
    print "Version: ".version."\n";
    exit(0);
}

my @files = ();
my %contents = ();
my %names = ();
my %gone = ();
my %errors = ();

unless ($ARGV[0] and $ARGV[0] eq "-ls") {
	print("Collecting...\n");
}
opendir(DOT, ".") or die "Can't open my own dir!\n";
my @dot = readdir(DOT);
foreach my $file (@dot) {
	if ($file =~ /\.device/) {
		push @files, $file;
	}
}
closedir(DOT);
find(\&collect, "./resources");
foreach my $file (@files) {
	open (MYFILE, $file);
	foreach my $line (<MYFILE>) {
		if ($line =~ /id\s*=\s*"[\w\s\.]+"/i
		 or $line =~ /file\s*=\s*"[\w\s\.]+"/i
		 or $line =~ /name\s*=\s*"[\w\s\.]+"/i
		 or $line =~ /namespace\s*=\s*"[\w\s\.]+"/i
		 or $line =~ /template\s*=\s*"[\w\s\.]+"/i) {
			push @{$contents{$file}}, $line;
		}
	}
	close MYFILE;
}
	
my $again = true;
while ($again) {
	$again = false;
	
	my %saved = ();

	unless ($ARGV[0] and $ARGV[0] eq "-ls") {
		print("Processing...\n");
	}
	foreach my $file (@files) {
		if ($gone{$file}) {
			next;
		}
		#print "File: $file\n";
		foreach (@{$contents{$file}}) {
	 		chomp;
			foreach my $name (keys %names) {
				if ($names{$name} eq $file) {
					next;
				}
				if ($saved{$names{$name}}) {
					next;
				}
				if (/"$name"/) {
					$saved{$names{$name}} = true;
				}
			}
		}
	}
	foreach (sort keys %names) {
		if ($saved{$names{$_}} or $gone{$names{$_}}) {
			next;
		}
		if ($ARGV[0] and $ARGV[0] eq "-rm") {
			print "Deleting: $names{$_}\n";
			unlink($names{$_});
			$gone{$names{$_}} = true;
		}
		else {
			unless ($gone{$names{$_}}) {
				unless ($ARGV[0] and $ARGV[0] eq "-ls") {
					print "Unused: $names{$_}\n";
				}
				else {
					print "$names{$_}\n";
				}
				$gone{$names{$_}} = true;
			} 
		}
		$again = true;
	}
}
unless ($ARGV[0] and $ARGV[0] eq "-ls") {
	print "Done\n";
}

sub collect {
	if (-d or /\.lua/i) {
		return;
	}
	my $file = $File::Find::name;
	# Get names
	if (/([\w\s]*\.dae)/i or /([\w\s]*\.tga)/i or /([\w\s]*\.png)/i or /([\w\s]*\.sg)/i) {
		$names{$1} = $file;
	}
	elsif (/materials_([\w\s]*)\.library/i) {
		my $namespace = "";
		open (MATERIAL, $_);
		my @lines = <MATERIAL>;
		close MATERIAL; 
		foreach my $line (@lines) {
			chomp($line);
			if ($line =~ /namespace\s*=\s*"([\w\s]+)"/i) {
				$namespace = $1;
			}
			if ($line =~ /id\s*=\s*"([\w\s]+)"/i) {
				$names{"$namespace.$1"} = $file;
			}			
		}
	}
	elsif (/([\w\s]*\.device)/i) {
	}
	else {
        unless ($errors{$file}) {
			unless ($ARGV[0] and $ARGV[0] eq "-ls") {
				print "Error! $file\n";
			}
            $errors{$file} = true;
        }
	}
	# Get files
	if (/\.dae/i or /\.tga/i or /\.png/i or /\.lua/i) {
		return;
	}
    push @files, $file;
}
