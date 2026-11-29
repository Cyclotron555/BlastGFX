#include <glib.h>
#include "../src/event_source.h"
int main(void) {
    GError *error=NULL; char *folder=g_dir_make_tmp("blastgfx-event-test-XXXXXX",&error); g_assert_no_error(error);
    const char *body[]={"var startX = 2; startX = 7; SetPosition(startX, 9);", "var totalItems = InstanceTotal(\"test\"); totalItems = totalItems + 1; if (totalItems != 2) throw new Exception(\"var assignment\"); if (KeyPressed(Key.Q)) { SetVelocity(100, 0); SetTimer(\"stop\", .25); }", "if (name == \"stop\") { Stop(); }"};
    char *code=event_source_build("Entity_test",FALSE,body),*path=g_build_filename(folder,"Entity.cs",NULL);
    g_assert_nonnull(strstr(code,"public override void OnStep()")); g_assert_nonnull(strstr(code,body[1]));
    g_assert_true(g_file_set_contents(path,code,-1,&error)); g_free(path); g_free(code);
    const char *timer_body[]={"Timer t = 1;", "t--;\nif t == 0 : X = 42;", NULL};
    code=event_source_build("Entity_countdown",FALSE,timer_body);
    path=g_build_filename(folder,"Countdown.cs",NULL);
    g_assert_nonnull(strstr(code,"private BlastGFX.Timer t = 1;"));
    g_assert_nonnull(strstr(code,"if (t == 0) { X = 42; }"));
    g_assert_true(g_file_set_contents(path,code,-1,&error)); g_free(path); g_free(code);
    const char *passive_body[]={NULL,NULL,NULL};code=event_source_build("Entity_passive",FALSE,passive_body);path=g_build_filename(folder,"Passive.cs",NULL);g_assert_true(g_file_set_contents(path,code,-1,&error));g_free(path);g_free(code);
    const char *with_body[]={NULL,"with (\"enemy\") { this.x += 10; with (this) { this.y += 2; } }",NULL};
    code=event_source_build("Entity_scope",FALSE,with_body);path=g_build_filename(folder,"Scope.cs",NULL);g_assert_true(g_file_set_contents(path,code,-1,&error));g_free(path);g_free(code);
    const char *destroy_body[]={NULL,"with (\"enemy\") { this.entityDestroy(); }",NULL};
    code=event_source_build("Entity_destroyer",FALSE,destroy_body);path=g_build_filename(folder,"Destroyer.cs",NULL);g_assert_true(g_file_set_contents(path,code,-1,&error));g_free(path);g_free(code);
    const char *level[]={"for (var i = 0; i < 6; i++) { if (i == 2) continue; if (i == 4) break; switch (i) { case 0: CreateEntity(\"first\", i * 50, 250); break; default: CreateEntity(\"test\", i * 50, 250); break; } }",NULL,NULL};
    code=event_source_build("Level_test",TRUE,level); path=g_build_filename(folder,"Level.cs",NULL);
    g_assert_true(g_file_set_contents(path,code,-1,&error)); g_free(path); g_free(code);
    /* Simulate saving a plain event file in VS Code, then refreshing on Run. */
    char *eventdir=g_build_filename(folder,"Scripts","Events","Entities",NULL);
    g_assert_cmpint(g_mkdir_with_parents(eventdir,0755),==,0);
    char *bodyfile=g_build_filename(eventdir,"test.GameLoop.code",NULL);
    char *edited=g_strconcat(body[1],"\n// saved in VS Code\n",NULL);
    g_assert_true(g_file_set_contents(bodyfile,edited,-1,&error));
    GKeyFile *metadata=g_key_file_new();
    g_key_file_set_string(metadata,"Events","Create",body[0]);
    g_key_file_set_string(metadata,"Events","StepFile","test.GameLoop.code");
    g_key_file_set_string(metadata,"Events","Timer",body[2]);
    char *ini=g_key_file_to_data(metadata,NULL,NULL),*inipath=g_build_filename(eventdir,"test.ini",NULL);
    g_assert_true(g_file_set_contents(inipath,ini,-1,&error));
    path=g_build_filename(folder,"Entity.cs",NULL); g_assert_cmpint(g_unlink(path),==,0); g_free(path);
    g_assert_true(event_sources_generate(folder,&error));
    char *generated=g_build_filename(folder,"Scripts","Entities","test.cs",NULL),*contents=NULL;
    g_assert_true(g_file_get_contents(generated,&contents,NULL,&error)); g_assert_nonnull(strstr(contents,edited));
    g_free(contents); g_free(generated); g_free(ini); g_free(inipath); g_key_file_unref(metadata); g_free(edited); g_free(bodyfile); g_free(eventdir);
    char *escaped=g_markup_escape_text(BlastGFX_SOURCE_DIR,-1);
    char *project=g_strdup_printf("<Project Sdk=\"Microsoft.NET.Sdk\"><PropertyGroup><OutputType>Exe</OutputType><TargetFramework>net10.0</TargetFramework><ImplicitUsings>enable</ImplicitUsings></PropertyGroup><ItemGroup><ProjectReference Include=\"%s/csharp/BlastGFX/BlastGFX.csproj\" /></ItemGroup></Project>",escaped); g_free(escaped);
    path=g_build_filename(folder,"Test.csproj",NULL); g_assert_true(g_file_set_contents(path,project,-1,&error)); g_free(project);
    char *program=g_build_filename(folder,"Program.cs",NULL);
    const char *test="using BlastGFX;\nvar r=new ScriptRuntime(); var e=new Game.Entities.Entity_test(); r.Add(e,0,0,\"test\"); if(e.X!=7 || e.Y!=9) throw new Exception(\"Create body\"); r.Tick(.1f,new[]{new KeyTransition(Key.Q,true,1)}); if(Math.Abs(e.X-17)>.001) throw new Exception(\"Step body\"); r.Tick(.25f,Array.Empty<KeyTransition>()); if(e.Speed!=0 || Math.Abs(e.X-17)>.001) throw new Exception(\"Timer body\"); var l=new Game.Levels.Level_test(); if(l.Creations.Count!=3 || l.Creations[2].X!=150 || l.Creations[0].Entity!=\"first\") throw new Exception(\"Level body\"); var ct=new Game.Entities.Entity_countdown(); var tr=new ScriptRuntime(); tr.Add(ct,0,0); tr.Tick(.5f,Array.Empty<KeyTransition>()); if(ct.X!=0) throw new Exception(\"early timer\"); tr.Tick(.5f,Array.Empty<KeyTransition>()); if(ct.X!=42) throw new Exception(\"countdown shorthand\"); var wr=new ScriptRuntime();var owner=new Game.Entities.Entity_scope();var one=new Game.Entities.Entity_passive();var two=new Game.Entities.Entity_passive();wr.Add(owner,0,0,\"owner\");wr.Add(one,0,0,\"enemy\");wr.Add(two,0,0,\"enemy\");wr.Tick(0,Array.Empty<KeyTransition>());if(one.x!=10||one.y!=2||two.x!=10||owner.x!=0)throw new Exception(\"with target or nested context\");var destroyer=new Game.Entities.Entity_destroyer();wr.Add(destroyer,0,0,\"destroyer\");wr.Tick(0,Array.Empty<KeyTransition>());if(!one.isDestroyed||!two.isDestroyed||owner.FindEntities(\"enemy\").Length!=0)throw new Exception(\"with destroy\");Console.WriteLine(\"PASS: body-only Create, Step, Timer and Level code compiles and executes\");";
    g_assert_true(g_file_set_contents(program,test,-1,&error));
    char *args[]={BlastGFX_DOTNET,"run","--project",path,NULL}; int status=0; char *out=NULL,*err=NULL;
    g_assert_true(g_spawn_sync(NULL,args,NULL,G_SPAWN_DEFAULT,NULL,NULL,&out,&err,&status,&error));
    g_print("%s%s",out,err); g_assert_true(g_spawn_check_wait_status(status,&error)); g_assert_no_error(error);
    g_free(out); g_free(err); g_free(program); g_free(path); g_free(folder); return 0;
}
