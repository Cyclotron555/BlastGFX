const vscode = require('vscode');
const api = require('./api.json');
function splitParameters(text) {let depth=0,start=0,result=[];for(let i=0;i<text.length;i++){if('<(['.includes(text[i]))depth++;else if('>)]'.includes(text[i]))depth--;else if(text[i]===','&&depth===0){result.push(text.slice(start,i).trim());start=i+1;}}if(text.slice(start).trim())result.push(text.slice(start).trim());return result;}
const selector = {language:'blastgfx', scheme:'file'};
const isLevel = doc => /[\\/]Events[\\/]Levels[\\/]/i.test(doc.uri.fsPath);
function available(doc) { return api.commands.filter(c => isLevel(doc) ? c.scope==='math' || ['CreateEntity','entityCount','InstanceTotal','RandomRange','IRandomRange','randomChoiceInt'].includes(c.name) : c.name !== 'CreateEntity'); }
function activate(context) {
 context.subscriptions.push(vscode.languages.registerCompletionItemProvider(selector, {
  provideCompletionItems(doc,pos) {
   const before=doc.lineAt(pos.line).text.slice(0,pos.character);
   if (/\bPathFacingMode\.\w*$/.test(before)) return ['Keep','Rotate','WalkingRows','FlipHorizontal'].map(name=>new vscode.CompletionItem(name,vscode.CompletionItemKind.EnumMember));
   if (/\bPathEndAction\.\w*$/.test(before)) return ['Stop','Restart','Continue','Reverse'].map(name=>new vscode.CompletionItem(name,vscode.CompletionItemKind.EnumMember));
   if (/\bMouseButton\.\w*$/.test(before)) return ['None','Left','Middle','Right','X1','X2'].map(name=>new vscode.CompletionItem(name,vscode.CompletionItemKind.EnumMember));
   if (/\bKey\.\w*$/.test(before)) return api.keys.map(name => new vscode.CompletionItem(name,vscode.CompletionItemKind.EnumMember));
   if (/\.\w*$/.test(before) && !/\bthis\.\w*$/.test(before)) {
    const receiver=before.match(/\b([A-Za-z_]\w*)\.\w*$/)?.[1];
    const source=doc.getText();
    const arrayReference=receiver&&new RegExp('\\bvar\\s+'+receiver+'\\s*=\\s*(?:(?:this\\.)?(?:entityReturnArray|FindEntities|arrayAdd|arrayInsert|arrayRemove|arrayRemoveAt|arrayCopy|arrayReverse|arraySort|arrayShuffle|arrayClear|arrayResize|arrayOrderAscending|arrayOrderDescending|arrayUnique|arraySlice|arrayJoin|arrayFilter|arrayOrderBy)\\s*\\(|new\\s*\\[)').test(source);
    if(arrayReference)return ['Length','count','total','first','last','high','low','average'].map(name=>{const item=new vscode.CompletionItem(name,vscode.CompletionItemKind.Property);item.documentation=name==='average'?'Mean of numeric values; check count > 0.':name==='total'?'Sum of numeric values; empty array sums to zero.':name==='high'||name==='low'?'Highest/lowest numeric value; numeric arrays only; check count > 0.':name==='first'||name==='last'?'End element; check count > 0 before reading.':'Number of array elements (not a sum).';return item;});
    const reference=receiver && new RegExp('\\b(?:var|EntityScript\\??)\\s+'+receiver+'\\s*=\\s*(?:this\\.)?(?:FindEntity|RandomEntity|entityChange)\\s*\\(').test(source);
    if(!reference)return [];
   }
   const commands=available(doc).map(c=>{
    const item=new vscode.CompletionItem(c.name,vscode.CompletionItemKind.Method);
    const params=c.parameters ? splitParameters(c.parameters).map(p=>p.split('=')[0].trim().split(' ').pop()) : [];
    item.detail=c.name+'('+c.parameters+')'; item.documentation=c.help;
    item.insertText=new vscode.SnippetString(c.name+'('+params.map((p,i)=>'${'+(i+1)+':'+(p==='button'?'MouseButton.Left':p==='key'?'Key.Q':p==='name'?'"timer"':p==='entity'?'"player"':p)+'}').join(', ')+')');
    item.command={command:'editor.action.triggerParameterHints',title:'Parameters'}; return item;
   });
   for(const [name,help] of Object.entries({...(!isLevel(doc)?api.properties:{}),...api.sharedProperties})) { const item=new vscode.CompletionItem(name,vscode.CompletionItemKind.Property);item.documentation=help;commands.push(item); }
   if(!isLevel(doc)) {
    const timer=new vscode.CompletionItem('Timer',vscode.CompletionItemKind.Class);
    timer.insertText=new vscode.SnippetString('Timer ${1:t} = ${2:100};');
    timer.documentation='Countdown in seconds. Declare once at event top level; t-- subtracts DeltaTime in Game Loop.'; commands.push(timer);
   }
   if(!isLevel(doc)) {const withBlock=new vscode.CompletionItem('with',vscode.CompletionItemKind.Keyword);withBlock.insertText=new vscode.SnippetString('with (${1:"enemy"}) {\n\tthis.${0}\n}');withBlock.documentation='Run a block on selected Entity references or all instances of a name. Inside use this. to target the selected entity.';commands.push(withBlock);}
   const arrayItem=new vscode.CompletionItem('array',vscode.CompletionItemKind.Snippet);arrayItem.insertText=new vscode.SnippetString('var ${1:values} = new[] { ${2:10, 20, 30} };');arrayItem.documentation='Fixed-size array; index starts at 0; .Length gives size.';commands.push(arrayItem);
   const eachLoop=new vscode.CompletionItem('foreach',vscode.CompletionItemKind.Keyword);eachLoop.insertText=new vscode.SnippetString('foreach (var ${1:item} in ${2:values}) {\n\t${0}\n}');eachLoop.documentation='Run statements once for each array element.';commands.push(eachLoop);
   const switchBlock=new vscode.CompletionItem('switch',vscode.CompletionItemKind.Keyword);
   switchBlock.insertText=new vscode.SnippetString('switch (${1:value}) {\n\tcase ${2:0}:\n\t\t${3:/* action */}\n\t\tbreak;\n\tdefault:\n\t\t${0}\n\t\tbreak;\n}');
   switchBlock.documentation='Choose a matching case based on one value. break ends the case; default handles unmatched values.';commands.push(switchBlock);
   const forLoop=new vscode.CompletionItem('for',vscode.CompletionItemKind.Keyword);
   forLoop.insertText=new vscode.SnippetString('for (var ${1:i} = 0; ${1:i} < ${2:count}; ${1:i}++) {\n\t${0}\n}');
   forLoop.documentation='Repeat statements: start once, check before each iteration, then advance. Runs within the current event, not across frames.';commands.push(forLoop);
   commands.push(new vscode.CompletionItem('Key',vscode.CompletionItemKind.Enum));
   for(const word of ['if','else','int','float','double','bool','string','true','false','var','this','null','case','default','break','continue','new']) commands.push(new vscode.CompletionItem(word,vscode.CompletionItemKind.Keyword));
   return commands;
  }
 },'.'));
 context.subscriptions.push(vscode.languages.registerHoverProvider(selector,{
  provideHover(doc,pos) {
   const range=doc.getWordRangeAtPosition(pos); if(!range)return;
   const word=doc.getText(range),c=available(doc).find(c=>c.name===word);
   if(c)return new vscode.Hover(['```csharp\n'+c.name+'('+c.parameters+')\n```',c.help]);
   if(api.sharedProperties?.[word])return new vscode.Hover(api.sharedProperties[word]);
   if(!isLevel(doc)&&api.properties[word])return new vscode.Hover(api.properties[word]);
  }
 }));
 context.subscriptions.push(vscode.languages.registerSignatureHelpProvider(selector,{
  provideSignatureHelp(doc,pos) {
   const text=doc.getText(new vscode.Range(new vscode.Position(0,0),pos));
   let depth=0,open=-1,commas=0,quote=null,escape=false;
   // Track nested calls; ignore delimiters inside quoted strings.
   const stack=[];
   for(let i=0;i<text.length;i++) {
    const ch=text[i]; if(quote){if(escape)escape=false;else if(ch==='\\')escape=true;else if(ch===quote)quote=null;continue;}
    if(ch==='"'||ch==="'"){quote=ch;continue;}
    if(ch==='(')stack.push({open:i,commas:0}); else if(ch===')')stack.pop();else if(ch===','&&stack.length)stack[stack.length-1].commas++;
   }
   if(!stack.length)return; ({open,commas}=stack[stack.length-1]);
   const match=text.slice(0,open).match(/\b(\w+)\s*$/);if(!match)return;
   const c=available(doc).find(c=>c.name===match[1]);if(!c)return;
   const sig=new vscode.SignatureInformation(c.name+'('+c.parameters+')',c.help);
   sig.parameters=c.parameters?splitParameters(c.parameters).map(p=>new vscode.ParameterInformation(p.trim())):[];
   const help=new vscode.SignatureHelp(); help.signatures=[sig];help.activeSignature=0;help.activeParameter=Math.min(commas,Math.max(0,sig.parameters.length-1));return help;
  }
 },'(',','));
}
module.exports={activate};
