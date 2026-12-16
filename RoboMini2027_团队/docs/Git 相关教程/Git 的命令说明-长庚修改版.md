# 如何书写Git命令来管理仓库

**我犯蠢了**

* 我写的时候没有查询bash的用法，只是跟着教程来学习。bash的注释是#，我全用了//
* 我需要请长庚来修复如此多的小BUG……没办法了
* 下次老老实实查陌生语言的基础用法

**基于Windows系统下的 Git Bash 的教程**

**Git Bash 的初始目录如下**

```bash
	>AAA@WhiteStar000>~
# 前者是我的微软账户名（当然这里是仅供参考的乱码），后面是我的机器名（也就是设置-主页中的名字）
# 这两个参数和git本身没有任何关系，只是Git Bash对你的欢迎~
```

**使用Git Bash写代码过程中的可能困惑点与注意事项**

1. Git Bash中虽然可以复制粘贴代码，但是**并没有CTRL+C/V快捷键**，需要右键选择`copy`或`paste`，或者使用特定的快捷键

   | 复制 | `Ctrl+Insert`，或鼠标**拖选即复制** |
   | ---- | ----------------------------------- |
   | 粘贴 | `Shift+Insert`，或 `Ctrl+Shift+V`   |

2. 有一些指令发出之后是没有任何及时内容反馈的，这很正常。如果程序输出了一个空行，就代表指令运行成功了。

   这些指令大多是创建、写入类指令，需要搭配读取指令来获得回复。
   
   **==慎用任何带有force、hard之类关键字的命令，他们通常是破坏性的、甚至是不可逆的==**
   
3. Git默认不会管理空的文件夹。

### 控制台操作类代码仓库

```bash
clear # 可以清除控制台上的所有代码，变的干净一点……
```

### 读取类代码库

#### 读取目录信息

```bash
ls # 用于读取目录下所有的文件，但不包括隐藏文件
```

```bash
ls -a # 读取包括隐藏文件在内的所有文件
```

```bash
ls -la # 强制读取包括隐藏文件在内的所有文件的详细信息 
```

```bash
ls -altr # 显示包括隐藏文件在内的所有文件的详细信息 在文件夹中使用通常会包括：
				# total 列出的内容一共占了多少个磁盘块
				# 权限位 链接数 属主 属组 大小 最后修改时间 名称
				# 在Git Bash上会长这样 -rw-r--r-- 1 whitestar000 197121 8774 Aug 13 2021 README.md
				# 权限位-rw-r--r-- 
					# 首位：文件类型 -为普通文件，d为目录，l为软链接
					# 2~4位：属主的权限 5~7位：属组的权限 8~10位：其他人的权限 
						# 其中三个数值r(可读)w(可写)x(可运行)，没有的权限就用-代替位置
             # 链接数1 表示有几个名字指向了这份数据。普通文件是1，目录会是2+子目录数
             # 属主whitestar000 创建者的Windows用户名
             # 属组197121 代表None，是Windows里面的默认组
             # 大小8774 代表文件的字节数，如果是目录，则是目录自身元数据占的块大小，不是里面内容的体积
             # 最后修改时间Aug 13 2021 距今6个月内显示月 日 时:分（如 Mar 20 23:36），更早的则显示 月 日 年
             # 文件名README.md 
```

```bash
ls -ltr # 按照修改时间列举目录下所有的文件，不含隐藏文件
```

```bash
git ls-files # 列举暂存区中的内容
```



#### 读取仓库与提交信息

```bash
git status # 查看仓库的状态
				# 将会包括：
				# ·当前所在的分支
				# ·与上游的差距
				# ·历史的提交信息
				# ·需要提交的变更
				# ·未跟踪的内容
```

```bash
git status -s # 查看简略的仓库状态
	?? README.md # 这是期望的返回，其中前两位代表了文件的状态
        ??：表示文件是未跟踪 (Untracked) 的新文件。
        A ：表示文件已被添加 (Added) 到暂存区（新文件）。
        M：表示文件在工作目录中被修改 (Modified)，但尚未暂存。
        M ：表示文件的修改已暂存，准备提交。
        MM：表示文件已被暂存，但之后在工作目录中又被修改了。
        D ：表示文件已被删除 (Deleted)，但删除操作尚未暂存。
        R ：表示文件已被重命名 (Renamed)。
        !!：表示文件被忽略 (Ignored) 需要添加后缀 --ignored 使用
```

```bash
git log # 查看历史的提交信息、提交ID以及提交内容
```

```bash
git log --oneline # 查看简洁的提交信息，只包括提交信息和ID
```

```bash
git reflog # 查看历史的操作记录
```

```bash
git remote -v # 查看仓库指向的远端仓库
```



#### 读取文件信息

```bash
cat README.md # 将README.md的所有内容显示出来
```

```bash
tail -5 README.md # 将README.md的最后五行展示
```



#### 读取提交者信息

```bash
git config --global --get user.name
git config --global --get user.email # 读取全局配置下的信息

git config --local --get user.name
git config --local --get user.email # 进入目录后读取仓库级信息

git config --global --list --show-origin # 确认配置的来源
```

```bash
git credential-manager github list # 读取凭据信息
```



## 创建仓库

### 第一步 目录管理

**目录，说简单点，就是一个文件夹。git会从这个文件夹里找你需要的东西。如果文件夹里没有，他就会报错。**

```bash
mkdir cangkuming # 创建一个目录
cd cangkuming # 进入一个目录，接下来的所有操作都会在这个目录中进行
cd "d/desktop/robotmaster_storage" # 如果是要访问一个已经建立好的文件夹，应该这么写
cd .. # 退出当前目录，返回上一级目录
cd # 回到主目录
cd / # 回到根目录

	>AAA@WhiteStar000>~/cangkuming # 这是cd之后期望的结果，值得注意的是，mkdir是没有及时反馈的。

mkdir cangkuming && cd cangkuming # 如果你是从零新建一个目录，可以把这两个操作合并执行，就像这样
```

### 第二步 将目录仓库git化

**这一步，是把目录变成一个仓库，并且把他交给Git托管**

```bash
git init # 将仓库git化，Git Bash会在你的仓库中创建一个.git隐藏文件

	Initialized empty Git repository in /Users/desktop/cangkuming/.git # 这是期望的及时输出文本
	>AAA@WhiteStar000>~/cangkuming>main # 这是期望的结果，其中main表示正处于主分支中
	# 由于git的不同版本，也可能会出现master，但都一样，无所谓

git init personal # 你也可以为仓库写一个新名字，这个时候git会在目录下新建一个文件夹作为仓库
	Initialized empty Git repository in /Users/desktop/cangkuming/personal/.git # 这是期望的及时输出文本
	>AAA@WhiteStar000>~/cangkuming # 这是期望的结果，需要cd进入personal，也就是真正的仓库，才会显示为main

cd personal
	>AAA@WhiteStar000>~/cangkuming/personal>main

```

### 或者 克隆仓库

**你也可以直接把Git Hub上开源的仓库克隆到本地**

```bash
git clone https://github.com/Avril000/cangkuming # 直接克隆一个公开的仓库，仓库会被克隆到你所在的目录下。克隆仓库不会自动进入仓库

	Cloning into `remote-repo`... # 期望的及时输出
	
# 如果克隆的目标是一个使用SSH的仓库，需要对应的权限才能克隆，这个放在远端讲
```

**当然，也可以克隆本地的仓库**

```bash
cp -rf cangkuming cangkuming1 # 将cangkuming这个仓库完全复制，命名为cangkuming1
# 理论上，Windows里面是cp，如果不行，改成copy
```



## 使用仓库

### 配置你的提交身份

**提交身份，包括GitHub账户名和相应的邮箱，代表着提交者的身份与权限**

#### 编辑提交身份

```bash
git config --global user.name "Avril000"
git config --global user.email "12345678@qq.com" # global代表了全局配置，在没有仓库配置时，git会默认调用

git config --local user.name "Whitestar000"
git config --local user.email "87654321@qq.com" # cd进入目录后，通过这两条指令来修改当前仓库的提交者信息
git config --local --unset user.name
git config --local --unset user.email # 同样进入目录之后，这两条指令会清除原本的仓库级信息。如果不再次输入，就会调用全局配置
```

#### 配置凭据

**凭据，决定了这台设备提交时的权限**

```bash
git credential-manager github logout Whitestar000 # 登出当前的账号
```

* 如果你的凭据是空值，在第一次提交时，git会要求你登录你提交身份的账号，并把他作为本机的凭据

### Git 的四种状态

1. 未跟踪（untrack） 新创建的，还未被git管理的文件
2. 未修改（unmodified）已经被git管理的，但内容没有变化的文件
3. 已修改（modified）已经被git管理，且相较于上轮有修改的文件
4. 已暂存（staged）已修改，且被提交到暂存区的文件

### 操作文件

**直接使用VSC进行文件处理当然是最快的，但如果没有VSC，以下是一些简单的代码**

#### 创建与写入文件

```bash
echo "this is a text" >README.md # 命令会把文本写入指定的文件中，如果文件不存在，则会创建该文件
echo "the second page" >>README.md # 两个>表示把内容追加到文件的结尾
echo "hello!" > temp/hello.md # 表示把文件生成在仓库中指定的文件夹中
```

```bash
mv README.md README2.txt # 命令会更改文件的名称或后缀名，以后方写的为定
```

```bash
vi README.md # 打开或新建文件，把光标放置在第一行
# 在git里面编辑文件统统是使用vim编辑
```

#### 暂存文件

```bash
git add README.md # 把README.md放入暂存区中

	>AAA@WhiteStar000>~/cangkuming>main + # 这是期望的状态，+代表仓库中出现了新的没有提交的内容
	
git rm --cached README.md # 把README.md从暂存区取出

git add *.txt # 使用通配符，可以把所有后缀名相同的文件一起提交到暂存区
git add . # 把当前文件夹下的所有文件提交到暂存区

# 如果出现：
	warning: in the working copy of '.gitignore', LF will be replaced by CRLF the next time Git touches it
	这行警告的意思是：Git 检测到你的 .gitignore 文件当前使用的是 LF 换行符（Linux/Mac 风格），但根据你的 Git 配置（通常在 Windows 上），它将在下一次被 Git 处理时自动将其转换为 CRLF 换行符（Windows 风格）。这是一个关于行尾符（Line Ending）差异的常见提示，并非错误，通常不会影响代码功能。
```

#### 提交文件

```bash
git commit -m "this is a test" # commit命令会提交所有处于暂存区中的文件。如果不写-m提交信息，git会进入一个交互界面来提示你为本次提交添加注解
	# git会默认使用vim编辑提交信息，使用方向键控制光标，按i进入编辑模式，按ESC回到命令模式，输入:wq保存并退出
```

#### 删除文件

* 你可以直接物理找到文件，删除掉，然后提交，或者采用命令

```bash
rm README.md # 物理删除掉本机上指定的文件
git add . # 删除也是一种操作，如果不提交，暂存区中这个文件还是存在的

git rm README.md # 这个命令就是上面两个的集合体，只是少了点容错，删错了就只能回退版本了
```

* 你也可以让git停止追踪一个文件，这样他就不会管理这个文件了

```bash
git rm --cached README.md # 停止管理指定的文件，但不会影响本地的文件
```

#### 忽略文件

* 通过创建`.gitignore`文件，可以让Git自动忽略特定的文件或文件类型

  **哪些文件应该被忽略？**

  1. 系统或者软件自动生成的文件
  2. 编译的中间产物和结果文件
  3. 运行时产生的日志、缓存、临时文件
  4. 涉及**==身份、口令、密钥==**等个人敏感信息
  5. 一些很大的文件……

```bash
echo README.md > .gitignore # Git会忽略README.md这个特定的文件。
echo *.md > .gitignore # 使用通配符忽略所有后缀名相同的文件
echo temp/ > .gitignore # 表示忽略temp文件夹

vi .gitignore # 使用vi编辑.gitignore文件
```

* 需要注意的是，如果是在添加文件到版本库后修改`.gitignore`文件，是无法作用到已经在版本库中的文件的，需要先删除版本库文件。
* **如果某个目录被忽略，`!` 也救不回它里面的文件**。（`.gitignore` 的 `!` 无法穿越被忽略的父目录。）
* 关于`.gitignore`的详细忽略规则，可以在[官网](https://git-scm.com/docs/gitignore)上查询。GitHub也准备了一些适配工作场景的`.gitignore`模板，可以[下载使用](https://github.com/github/gitignore)

```txt
#所有以井号开头的行和空行会被直接忽略

#忽略所有的.a文件
*.a

#但不忽略所有的lib.a文件，即使前面忽略了所有.a文件，也会生效
!lib.a

#只忽略当前目录下第一级的TODO文件，但不忽略其他子目录下的TODO文件
/TODO

#忽略任何目录下的build文件
build/

#忽略doc文件夹下第一级中的txt文件，但不忽略其子文件夹中的txt文件
doc/*.txt

#忽略doc文件夹下以及所有子目录中的pdf文件
doc/**/*.pdf
```

* 值得注意的是，`.gitignore`遵循自上而下执行

```txt
*.a
!lib.a
*.a
#这么做，lib.a最后还是会被忽略掉
```



### 控制版本

#### 回退

```bash
# 下面写的1234a统统代表需要回退的版本ID。如果是要回退到上一个版本，也可以写 HEAD^
git reset --soft 1234a # 将仓库回退到版本，但不会清除工作区和暂存区中的新内容。 
git reset --hard 1234a # 将仓库回退到版本，并且清除工作区和暂存区中的新内容。谨慎使用！
git reset --mixed 1234a # 将仓库回退到版本，保留工作区但清除暂存区中的新内容
# 如果不加入后缀，会默认调用mixed

git restore README.md #把某个文件恢复成上次提交的样子

git remote remove <名字> #删掉多余的远端
```

#### 回溯命令!

**git中的大多数操作都是可以回溯的，真的误操作了也能补救**

```bash
git reflog # 查看历史的操作记录
# 然后回退到误操作前的版本就行了
# 但是，只有操作之前提交过的文件可以恢复，所以只是一个补救，还是小心操作

git reflog                  # 找到误操作前的 commit
git reset --hard <commit>   # 回退过去
# 或者更省事：直接回上一次操作前
git reset --hard HEAD@{1}
```

#### 比较差异

```bash
git diff # 没有后缀时默认比较工作区和暂存区文件的差异
git diff HEAD # 比较工作区与版本库中内容的不同
git diff --cached # 比较暂存区与版本库中内容的不同
git diff 1234a 4321b # 比较两个特定版本间的差异
git diff 1234a HEAD # 比较特定版本与当前版本间的差异
git diff HEAD~ HEAD # HEAD~或者HEAD^都表示上一个版本 HEAD~n表示HEAD之前的第n个版本
git diff HEAD README.md # 可以在所有命令末尾加上文件名来比较特定文件的变化
git diff a b # 可以加上两个分支的名字来比较分支的不同

# 期望的输出：
	diff --git a/README.md b/README.txt # 显示变更文件在文件名层面的变更
	index 55bd0ac..a64d9e2 100644 # 显示前后文件哈希值的前六位和文件的权限数字
	--- a/README.md # 旧版本
	+++ b/README.txt # 新版本
	@@ -1 +1 @@ # 旧文件从第 1 行起、新文件从第 1 行起的变化块定位
	-333
	+444 # 显示具体的变化
# 如果没有不同，就会输出空值
```

## 使用远端仓库

**基于GitHub的教程**

#### GitHub仓库的两种提交方式

* GitHub提供HTTPS和SSH两种提交方式，后者只要有SSH密钥即可提交，比较方便。
* 目前主流的方式是使用SSH，但新手或者一些简单的重要性低的仓库使用HTTPS也行。
* GitHub 从 2021 年 8 月起就取消了密码验证，现在走的是：Git Credential Manager（凭据管理器） 或 Personal Access Token。


#### 配置SSH密钥


```bash
cd .ssh # 进入ssh目录
	mkdir -p ~/.ssh # 如果你的电脑上报错没有ssh目录，使用这个代码生成一个

ssh-keygen -t rsa -b 4096 # 生成密钥，并指定rsa协议和生成大小4096	

	Generating public/private rsa key pair.
	Enter file in which to save the key(/Users/whitestar000/.ssh/id_rsa):
	# 这是期望的输出。如果是第一次创建，直接回车生成id_rsa密钥即可。
	# 如果已经配置过了，不要回车，否则id_rsa会被不可逆的覆盖掉，需要输入新的文件名
	
	Enter passphrase (empty for no passphrase):
	# passphrase是对密钥加密，一般情况下不写，直接回车跳过即可。在克隆的时候遇到，如果没有特殊说明，一般跳过就行
	
#GitHub 现在更推荐 ssh-keygen -t ed25519 -C "备注文字" 格式的密钥
```

* 操作后，会在ssh目录下生成两个新的文件

```bash
# 假定上一步我起名为test
………… test # 没有后缀名的是私钥文件，不要给任何人
………… test.pub # pub结尾的是公钥文件，打开文件夹复制内容，在GitHub个人页面的 SSH and GPG keys中配置上传。
```

* 如果是切换密钥，需要创建一个config文件并添加下面的内容。这样，在访问GitHub的时候就会默认使用这个密钥
* 如果文件名就是默认的 `id_rsa`，不写 config 也能连上，会自动匹配

```txt
# github
Host github.com
HostName github.com
PreferredAuthentications publickey
IdentityFile ~/.ssh/test # 一定要指向文件哦
```

> config 的用途点在：
>
> **① 文件名不是默认的**
> **② 一个 GitHub 挂多个账号** ← **你有两个账号，这条你会用得上**

* ssh配置是针对个人主机的，与其他人克隆你的仓库无关

#### 本地仓库与远端仓库的交互

**这里都是和自己的仓库交互，如果是其他人的仓库需要参考之前的教程**

```bash
git push # 用于向远端仓库推送本地的代码
git pull # 用于从远端仓库拉取代码，默认会在后面添加到 git pull origin main

git push origin main:master # 这两个是全拼，可以指定分支拉取的细节。正常情况直接用简写就行
git pull origin main:master

git fetch #只把远端信息拉下来看，不动工作区
```

#### 将本地仓库与GitHub仓库关联

```bash
git remote add origin git@github.com:………… # 在GitHub上首先创建一个空仓库，然后复制GitHub给出的代码，在需要的仓库中执行
git push -u origin main # 把本地的main分支和远端的main分支关联 第一次推送一定要写全拼

# 如果报错，需要查看本地分支的名称是否是默认的main，可以通过以下方式修补
git branch -M main # 把本地的分支重命名为main
git config --global init.defaultBranch main # 这一条会直接把git的配置改掉，以后都是默认main了
git push -u origin master:main # 或者使用这个命令的全写 git push -u <远端主机名><本地分支名>:<远端分支名>
```

*如果远端仓库更名了，需要更新本地仓库的指向*

```bash
git remote set-url origin https://github.com/用户名/新仓库名.git
或者
git remote set-url origin git@github.com:用户名/新仓库名.git
```







