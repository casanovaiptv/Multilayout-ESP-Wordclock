/* global process */

module.exports = function(grunt) {

	grunt.initConfig({

		settings: {
			tempDirectory: process.env.PIO_WEBPAGE_TEMP || ".pio/build/webpage",
			srcDirectory: "webpage",
			target: process.env.PIO_WEBPAGE_TARGET || "include/WebPageContent.gen.inc"
		},

		clean: {
			temp: ["<%= settings.tempDirectory %>"]
		},

		eslint: {
			options: {
				overrideConfigFile: "eslintrc.json"
			},
			files: [
				"Gruntfile.js",
				"<%= settings.srcDirectory %>/script.js",
				"<%= settings.srcDirectory %>/i18n.js",
				"<%= settings.srcDirectory %>/language/*.js"
			]
		},

		stylelint: {
			all: ["<%= settings.srcDirectory %>/style.css"]
		},

		htmllint: {
			files: ["<%= settings.srcDirectory %>/index.html"],
			options: {
				"id-class-style": "dash",
				"attr-bans": ["align", "background", "bgcolor", "border", "frameborder", "longdesc", "marginwidth", "marginheight", "scrolling", "width"],
				"line-end-style": false,
				"attr-name-ignore-regex": "[viewBox|gradientUnits]",
				"tag-name-lowercase": false
			}
		},

		htmlmin: {
			dev: {
				options: {
					removeComments: true,
					collapseWhitespace: true,
					removeRedundantAttributes: true,
					removeScriptTypeAttributes: true,
					removeStyleLinkTypeAttributes: true,
					minifyJS: true,
					minifyCSS: true
				},
				files: {
					"<%= settings.tempDirectory %>/index.html": "<%= settings.tempDirectory %>/index.html"
				}
			}
		},

		cssmin: {
			dev: {
				files: [{
					expand: true,
					cwd: "<%= settings.srcDirectory %>",
					src: ["*.css", "!*.min.css"],
					dest: "<%= settings.tempDirectory %>"
				}]
			}
		},

		terser: {
			dev: {
				files: [{
					expand: true,
					cwd: "<%= settings.srcDirectory %>",
					src: ["*.js", "!*.min.js"],
					dest: "<%= settings.tempDirectory %>"
				},
				{
					expand: true,
					cwd: "<%= settings.srcDirectory %>/language/",
					src: ["**/*"],
					dest: "<%= settings.tempDirectory %>/language/"
				}]
			}
		},

		version: {
			index: {
				options: {
					prefix: "<span id=\"version\" class=\"version\">"
				},
				src: "<%= settings.tempDirectory %>/index.html"
			}
		},

		replace: {
			pioenv: {
				options: {
					patterns: [{
						match: /PIOENVIRONMENTPLACEHOLDER/g,
						replacement: process.env.PIO_ENV_NAME || "unknown"
					}]
				},
				files: [{
					expand: true,
					overwrite: true,
					src: "<%= settings.tempDirectory %>/index.html"
				}]
			}
		},

		copy: {
			index: {
				src: "<%= settings.srcDirectory %>/index.html",
				dest: "<%= settings.tempDirectory %>/index.html"
			},
			icons: {
				files: [{
					expand: true,
					cwd: "<%= settings.srcDirectory %>/icons/",
					src: ["*.svg"],
					dest: "<%= settings.tempDirectory %>/icons/"
				}]
			},
			minified_js_files: {
				files: [{
					expand: true,
					cwd: "node_modules/minified/",
					src: ["minified-web.js"],
					dest: "<%= settings.tempDirectory %>"
				}, {
					expand: true,
					cwd: "node_modules/@jaames/iro/dist/",
					src: ["iro.min.js"],
					dest: "<%= settings.tempDirectory %>"
				}, {
					expand: true,
					cwd: "node_modules/i18next",
					src: ["i18next.min.js"],
					dest: "<%= settings.tempDirectory %>"
				}, {
					expand: true,
					cwd: "node_modules/i18next-browser-languagedetector",
					src: ["i18nextBrowserLanguageDetector.min.js"],
					dest: "<%= settings.tempDirectory %>"
				}]
			},
			minified_css_files: {
				files: [{
					expand: true,
					cwd: "node_modules/purecss/build",
					src: ["*-min.css"],
					dest: "<%= settings.tempDirectory %>"
				}]
			},
			html_to_h: {
				options: {
					process: function(content, srcpath) {
						const fs = require("fs");
						const buffer = fs.readFileSync(srcpath);
						let hexValues = [];
						for (let i = 0; i < buffer.length; i++) {
							hexValues.push("0x" + buffer[i].toString(16).padStart(2, "0"));
						}

						let gen = "// generated file -- do not modify\n";
						gen += "#include <stdint.h>\n";
						gen += "#include <pgmspace.h>\n\n";
						gen += "const uint8_t html_code[] PROGMEM = {\n  ";
						gen += hexValues.join(", ");
						gen += "\n};\n";
						gen += "const uint32_t html_size = " + buffer.length + ";\n";
						return gen;
					},
					noProcess: ["**/*.gz"]
				},
				src: "<%= settings.tempDirectory %>/index.html.gz",
				dest: "<%= settings.target %>"
			}
		},

		assets_inline: {
			dev: {
				options: { assetsDir: "<%= settings.tempDirectory %>/" },
				files: { "<%= settings.tempDirectory %>/index.html": "<%= settings.tempDirectory %>/index.html" }
			}
		},

		compress: {
			main: {
				options: { mode: "gzip", level: 9 },
				files: [{
					expand: true,
					cwd: "<%= settings.tempDirectory %>",
					src: ["index.html"],
					dest: "<%= settings.tempDirectory %>",
					ext: ".html.gz"
				}]
			}
		}
	});

	// Linters
	grunt.loadNpmTasks("grunt-stylelint");
	grunt.loadNpmTasks("grunt-eslint");
	grunt.loadNpmTasks("grunt-htmllint");
	grunt.loadNpmTasks("grunt-contrib-htmlmin");
	grunt.loadNpmTasks("grunt-contrib-cssmin");
	grunt.loadNpmTasks("grunt-terser");
	grunt.loadNpmTasks("grunt-assets-inline");
	grunt.loadNpmTasks("grunt-contrib-copy");
	grunt.loadNpmTasks("grunt-contrib-clean");
	grunt.loadNpmTasks("grunt-version");
	grunt.loadNpmTasks("grunt-replace");
	grunt.loadNpmTasks("grunt-contrib-compress");

	grunt.registerTask("layout-previews", function() {
		const state = grunt.file.read("include/WordClockState.h");
		const previews = {};
		const headers = grunt.file.expand("include/WordClockTypes/*.hpp");
		const layoutPattern = /X\(\w+,\s*(\d+),\s*(\w+)\)/g;
		let layout;
		while ((layout = layoutPattern.exec(state)) !== null) {
			const header = headers.find(path => new RegExp("\\b" + layout[2] + "\\s*;").test(grunt.file.read(path)));
			if (!header) grunt.fail.fatal("Missing layout definition: " + layout[2]);
			const rows = [];
			const rowPattern = /^\s*\*\s*(\d+)\s*\|\s*(.+)$/gm;
			let row;
			while ((row = rowPattern.exec(grunt.file.read(header))) !== null) {
				const letters = row[2].trim().split(/\s+/);
				if (Number(row[1]) !== rows.length || letters.length !== 11) {
					grunt.fail.fatal("Invalid 10×11 preview row: " + header);
				}
				rows.push(letters);
			}
			if (rows.length !== 10) grunt.fail.fatal("Invalid preview row count: " + header);
			previews[layout[1]] = rows.reduce((letters, current) => letters.concat(current), []);
		}
		const index = grunt.file.read("webpage/index.html");
		const options = index.match(/<select name="front-layout"[\s\S]*?<\/select>/)[0];
		const ids = options.match(/value="\d+"/g).map(option => option.match(/\d+/)[0]);
		if (ids.some(id => !previews[id])) grunt.fail.fatal("Missing selectable layout preview");
		grunt.file.write(grunt.config.get("settings.tempDirectory") + "/layout-previews.js",
			"window.layoutPreviews=" + JSON.stringify(previews) + ";");
	});

	// Validate the embedded JavaScript after inlining and minification.
	grunt.registerTask("check-embedded-scripts", function() {
		const vm = require("node:vm");
		const html = grunt.file.read(grunt.config.get("settings.tempDirectory") + "/index.html");
		const scripts = Array.from(html.matchAll(/<script\b[^>]*>([\s\S]*?)<\/script>/gi));
		if (scripts.length === 0) grunt.fail.fatal("Missing embedded JavaScript");
		scripts.forEach((script, index) => {
			try {
				// eslint-disable-next-line no-new -- compiling without executing is the test
				new vm.Script(script[1], { filename: "embedded-script-" + index + ".js" });
			} catch (error) {
				grunt.fail.fatal("Embedded JavaScript " + index + ": " + error.message);
			}
		});
	});

	grunt.registerTask("lint", ["eslint", "stylelint", "htmllint"]);

	grunt.registerTask("build", [
		"lint",
		"clean:temp",
		"cssmin",
		"copy:minified_css_files",
		"terser",
		"copy:minified_js_files",
		"copy:index",
		"layout-previews",
		"copy:icons",
		"version:index",
		"replace:pioenv",
		"assets_inline",
		"htmlmin",
		"check-embedded-scripts",
		"compress",
		"copy:html_to_h"
	]);

	grunt.registerTask("default", ["build"]);
};
