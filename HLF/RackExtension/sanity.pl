# Copyright 2012 Blamsoft, Inc.

use strict;
use warnings;
use constant true => 1;
use constant false => 0;

my @hdgui = ();
my @motherboard = ();
my @texts = ();
my $errors = 0;
my $warnings = true;

if ($ARGV[0] and $ARGV[0] eq "-e") {
	$warnings = false;
} 

# Read hdgui
open (MYFILE, "./GUI/resources/scripts/hdgui.lua");
while (<MYFILE>) {
	chomp;
	push @hdgui, $_;
}
close MYFILE;

# Read motherboard_def
open (MYFILE, "./motherboard_def.lua");
while (<MYFILE>) {
	chomp;
	push @motherboard, $_;
}
close MYFILE;

# Read texts
open (MYFILE, "./Resources/English/texts.lua");
while (<MYFILE>) {
	chomp;
	if (/-- ui_texts/) {
		last;
	}
	push @texts, $_;
}
close MYFILE;

# verify that properties exist
foreach my $line (@hdgui) {
	if ($line =~ /\/custom_properties\/(\w*)/
	 or $line =~ /\/audio_inputs\/(\w*)/
	 or $line =~ /\/audio_outputs\/(\w*)/
	 or $line =~ /\/cv_inputs\/(\w*)/
	 or $line =~ /\/cv_outputs\/(\w*)/) {
		my $property = $1;
		if ($property eq "builtin_onoffbypass") {
			next;
		}
		#print "Checking $property...\n";
		my $found = false;
		foreach my $def (@motherboard) {
			if ($def =~ /\W$property = jbox/) {
				if ($found eq true) {
					print "Error: $property found again!\n";
					$errors++;
				}
				$found = true;
			}  
		}
		if (!$found) {
			print "Error: property $property in hdgui not found in motherboard_def!\n";
			$errors++;
		} 
	}
}

# verify that every property is used
foreach my $def (@motherboard) {
	if ($def =~ /\W(\w*) = jbox/) {
		if ($1 eq "ui_name" or $1 eq "ui_type"
		 or $1 eq "template" or $1 eq "instance"
		 or $1 eq "short_ui_name") {
			next;
		}
		my $property = $1; 
		#print "Checking $property...\n";
		my $found = false;
		foreach my $line (@hdgui) {
			if ($line =~ /\/$property"/) {
				if ($found eq true) {
					if ($warnings) {
						print "Warning: $property used again!\n";
					}
				}
				$found = true;
			}  
		}
		if (!$found) {
			print "Error: $property not found!\n";
			$errors++;
		}
	}
}

# verify that properties are defined
foreach my $used_def (@motherboard) {
	if ($used_def =~ /\/\w*\/(\w*)"/) {
		my $property = $1;
		if ($property eq "builtin_onoffbypass") {
			next;
		}	 
		#print "Checking $property...\n";
		my $found = false;
		foreach my $def (@motherboard) {
			if ($def =~ /\W$property = jbox/) {
				if ($found eq true) {
					print "Error: $property found again!\n";
					$errors++;
				}
				$found = true;
			}  
		}
		if (!$found) {
			print "Error: $property not found!\n";
			$errors++;
		}
	}
}

# verify that strings are defined
foreach my $def (@motherboard) {
	my @matches = $def =~ /ui_text\("\^?[-\w\s\/]*"\)/g;
	foreach my $match (@matches) {
		$match =~ /ui_text\("(\^?)([-\w\s\/]*)"\)/;
		#print "Checking \"$1$1\"\n";
		my $caret = $1;
		my $bscaret = "";
		if ($1) {
			$bscaret = "\\^";
		}
		my $used = $2;
		my $found = false;
		foreach my $text (@texts) {
			if ($text =~ /\["$bscaret$used"\] = /) {
				if ($found eq true) {
					print "Error: \"$caret$used\" defined again!\n";
					$errors++;
				}
				$found = true;
			}  
		}
		if (!$found) {
			print "Error: \"$caret$used\" not defined!\n";
			$errors++;
		}
	}
}

# verify that strings are used
foreach my $text (@texts) {
	if ($text =~ /\["(\^?)([-\w\s\/]*)"\] = /) {
		#print "Checking \"$1\"\n";
		my $caret = $1;
		my $bscaret = "";
		if ($1) {
			$bscaret = "\\^";
		}
		my $defined = $2;
		my $found = false;
		foreach my $def (@motherboard) {
			if ($def =~ /ui_text\("$bscaret$defined"\)/) {
				if ($found eq true) {
					if ($warnings) {
						print "Warning: \"$caret$defined\" used again!\n";
					}
				}
				$found = true;
			}  
		}
		if (!$found) {
			print "Error: \"$caret$defined\" not used!\n";
			$errors++;
		}
	}
}
if ($errors) {
	exit($errors);
}
